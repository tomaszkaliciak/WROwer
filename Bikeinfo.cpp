#include "Bikeinfo.h"
#include <iostream>


void BikeInfo::startCollection() {

    openDb();
    createTablesInDb();

    QNetworkRequest request {QUrl{"https://gbfs.nextbike.net/maps/gbfs/v2/nextbike_pl/pl/free_bike_status.json"}};
    request.setHeader(QNetworkRequest::UserAgentHeader, "QtHttpClient/1.0");

    QNetworkReply *reply = manager_.get(request);

    QObject::connect(reply, &QNetworkReply::finished, this, [this, reply]() {
        if (reply->error() == QNetworkReply::NoError) {
            QJsonDocument doc = QJsonDocument::fromJson(reply->readAll());
            QJsonObject json = doc.object();
            QJsonValueRef timestamp = json["last_updated"];
            qint64 timestamp_val = timestamp.toInteger();
            QJsonValueRef data = json["data"];
            QJsonArray bikes = data.toObject()["bikes"].toArray();


            QVector<BikeLocationEntry> bikeLocationEntries;
            QList<QGeoCoordinate> cords;

            for (const auto& elem : bikes)
            {
                const auto elemObject = elem.toObject();
                const auto bike_id = elemObject["bike_id"].toString();
                const auto vehicleType = elemObject["vehicle_type_id"].toString();
                const auto lat = elemObject["lat"].toDouble();
                const auto lon = elemObject["lon"].toDouble();

                QGeoCoordinate cord;
                cord.setLatitude(lat);
                cord.setLongitude(lon);
                cords.push_back(cord);
                bikeLocationEntries.push_back(BikeLocationEntry{
                    .name = bike_id,   .lat = lat, .lon = lon, .vehicleType = vehicleType, .lastUpdated = timestamp_val, });
            }


            std::cout << doc.toJson(QJsonDocument::Indented).toStdString() << std::endl;

            addBikeEntries(bikeLocationEntries);
            emit bikeLocationsUpdated(cords);

        } else {
            std::cerr << "HTTP GET failed: " << reply->errorString().toStdString() << std::endl;
        }

        reply->deleteLater();
    });

}


void BikeInfo::openDb() {
    QSqlDatabase db = QSqlDatabase::addDatabase("QSQLITE");
    db.setDatabaseName("wrowerdb.sqlite");
    bool ok = db.open();
    std::cout << __func__ << ": " << ok << std::endl;
}

void BikeInfo::createTablesInDb() {

    QSqlQuery pragmaQuery;
    if (not pragmaQuery.exec("PRAGMA foreign_keys = ON;")) {
        std::cerr << __func__ << ": " << pragmaQuery.lastError().text().toStdString() << std::endl;
        return;
    }

    QSqlQuery query1;
    QString sql1 = R"(
            CREATE TABLE IF NOT EXISTS bikes (
                id INTEGER PRIMARY KEY AUTOINCREMENT,
                name TEXT NOT NULL,
                vehicle_type TEXT NOT NULL,
                UNIQUE(name, vehicle_type)
            ))";

    if (not query1.exec(sql1)) {
        std::cerr << __func__ << ": " << query1.lastError().text().toStdString() << std::endl;
        return;
    }

    QSqlQuery query2;
    QString sql2 = R"(
            CREATE TABLE IF NOT EXISTS bike_position (
                id INTEGER PRIMARY KEY AUTOINCREMENT,
                last_updated INTEGER NOT NULL,
                lon REAL NOT NULL,
                lat REAL NOT NULL,
                bike_id INTEGER NOT NULL,
                FOREIGN KEY (bike_id) REFERENCES bikes(id)
                    ON DELETE CASCADE
                    ON UPDATE NO ACTION,
                UNIQUE(bike_id, last_updated)
            ))";

    if (not query2.exec(sql2)) {
        std::cerr << __func__ << ": " << query2.lastError().text().toStdString() << std::endl;
        return;
    }
}


void BikeInfo::loadCache() {
    bikeIdCache_.clear();
    QSqlQuery query("SELECT id, name, vehicle_type FROM bikes");
    while (query.next()) {
        int id = query.value(0).toInt();
        QString name = query.value(1).toString();
        QString type = query.value(2).toString();
        bikeIdCache_.insert({name, type}, id);
    }
}

bool BikeInfo::addBikeEntries(const QVector<BikeLocationEntry>& entries) {
    QSqlDatabase db = QSqlDatabase::database();
    if (not db.transaction()) return false;

    QSqlQuery insertBikeQuery;
    insertBikeQuery.prepare("INSERT INTO bikes (name, vehicle_type) VALUES (:name, :type)");

    QSqlQuery insertPosQuery;
    insertPosQuery.prepare("INSERT OR IGNORE INTO bike_position (lon, lat, last_updated, bike_id) VALUES (:lon, :lat, :updated, :bike_id)");

    for (const auto& entry : entries) {
        QPair<QString, QString> key(entry.name, entry.vehicleType);
        int bikeId = bikeIdCache_.value(key, -1);

        if (bikeId == -1) {
            insertBikeQuery.bindValue(":name", entry.name);
            insertBikeQuery.bindValue(":type", entry.vehicleType);
            if (not insertBikeQuery.exec()) {
                db.rollback();
                return false;
            }
            bikeId = insertBikeQuery.lastInsertId().toInt();
            bikeIdCache_.insert(key, bikeId);
        }

        insertPosQuery.bindValue(":lon", entry.lon);
        insertPosQuery.bindValue(":lat", entry.lat);
        insertPosQuery.bindValue(":updated", entry.lastUpdated);
        insertPosQuery.bindValue(":bike_id", bikeId);
        if (not insertPosQuery.exec()) {
            db.rollback();
            return false;
        }
    }

    return db.commit();
}


