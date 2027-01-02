#include "BikeInfoDb.h"
#include <iostream>
#include <QTimer>


void BikeInfoDb::startCollection() {

    openDb();
    createTablesInDb();
    loadCache();
    startPolling();
}

void BikeInfoDb::startPolling() {
    using namespace std::chrono_literals;

    auto *timer = new QTimer(this);
    timer->setInterval(5 * 60s);

    QObject::connect(timer, &QTimer::timeout, this, &BikeInfoDb::fetchBikes);

    fetchBikes();
    timer->start();
}

void BikeInfoDb::fetchBikes() {
    QNetworkRequest request{QUrl{"https://gbfs.nextbike.net/maps/gbfs/v2/nextbike_pl/pl/free_bike_status.json"}};
    request.setHeader(QNetworkRequest::UserAgentHeader, "QtHttpClient/1.0");

    QNetworkReply *reply = manager_.get(request);

    QObject::connect(reply, &QNetworkReply::finished, this, [this, reply]() {
        if (reply->error() == QNetworkReply::NoError) {
            std::cerr << "HTTP GET success: " << std::endl;

            parseNetworkQueryResult(reply);
        } else {
            std::cerr << "HTTP GET failed: " << reply->errorString().toStdString() << std::endl;
        }
        reply->deleteLater();
    });
}

void BikeInfoDb::parseNetworkQueryResult(QNetworkReply* networkReply) {
    QJsonDocument doc = QJsonDocument::fromJson(networkReply->readAll());
    QJsonObject json = doc.object();
    QJsonValueRef timestamp = json["last_updated"];
    qint64 timestamp_val = timestamp.toInteger();
    QJsonValueRef data = json["data"];
    QJsonArray bikes = data.toObject()["bikes"].toArray();

    QVector<TrackedBike> trackedBikes;


    for (const auto& elem : bikes)
    {
        const auto elemObject = elem.toObject();
        const auto bike_id = elemObject["bike_id"].toString();
        const auto vehicleType = elemObject["vehicle_type_id"].toString();
        const auto lat = elemObject["lat"].toDouble();
        const auto lon = elemObject["lon"].toDouble();


        trackedBikes.push_back(TrackedBike{
            .name = bike_id, .vehicleType = vehicleType, .locations = QVector<LocationSnapshot>{{ .lat = lat, .lon = lon, .lastUpdated = timestamp_val}}});
    }

    std::vector<std::pair<QString, std::vector<std::pair<double, double>>>> rawRoutes;
    std::vector<std::pair<QString, std::pair<double, double>>> rawPosition;

    addBikeEntries(trackedBikes);

    for (const auto& bike : idToBike_.values())
    {
        std::vector<std::pair<double, double>> locations;

        for (const auto& location : bike.locations)
        {
            locations.emplace_back(location.lon, location.lat);
        }

        if (locations.size() > 1)
        {
            rawRoutes.push_back(std::make_pair(bike.name, locations));
        }

        if (not locations.empty())
        {
            rawPosition.push_back(std::make_pair(bike.name, locations.back()));
        }
    }

    emit bikeRouteUpdated(rawRoutes);
    emit bikeLocationUpdated(rawPosition);
}

void BikeInfoDb::openDb() {
    QSqlDatabase db = QSqlDatabase::addDatabase("QSQLITE");
    db.setDatabaseName("wrowerdb.sqlite");
    bool ok = db.open();
    std::cout << __func__ << ": " << ok << std::endl;
}

void BikeInfoDb::createTablesInDb() {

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


void BikeInfoDb::loadCache() {
    idToBike_.clear();

    QSqlQuery query("SELECT id, name, vehicle_type FROM bikes ORDER BY id ASC");

    while (query.next()) {
        int id = query.value(0).toInt();
        QString name = query.value(1).toString();
        QString type = query.value(2).toString();

        idToBike_.insert(id, TrackedBike{.name = name, .vehicleType = type});
    }

    QSqlQuery query2("SELECT bike_id, lon, lat, last_updated FROM bike_position ORDER BY id ASC");

    while (query2.next()) {
        int id = query2.value(0).toInt();
        double lon= query2.value(1).toDouble();
        double lat = query2.value(2).toDouble();
        qint64 lastUpdated = query2.value(3).toLongLong();
        idToBike_[id].locations.push_back(LocationSnapshot{.lat = lat, .lon = lon, .lastUpdated = lastUpdated});
    }
}

bool BikeInfoDb::addBikeEntries(const QVector<TrackedBike>& entries) {

    std::cout << __func__ << std::endl;

    QSqlDatabase db = QSqlDatabase::database();
    if (not db.transaction()) return false;

    QSqlQuery insertBikeQuery;
    insertBikeQuery.prepare("INSERT OR IGNORE INTO bikes (name, vehicle_type) VALUES (:name, :type)");

    QSqlQuery selectBikeIdQuery;
    selectBikeIdQuery.prepare("SELECT id FROM bikes WHERE name = :name AND vehicle_type = :type");

    QSqlQuery insertPosQuery;
    insertPosQuery.prepare("INSERT OR IGNORE INTO bike_position (lon, lat, last_updated, bike_id) VALUES (:lon, :lat, :updated, :bike_id)");

    for (const auto& entry : entries) {    
        insertBikeQuery.bindValue(":name", entry.name);
        insertBikeQuery.bindValue(":type", entry.vehicleType);
        if (not insertBikeQuery.exec()) {
            db.rollback();
            std::cout << __func__ << " rollback 1 " << std::endl;
            return false;
        }
        selectBikeIdQuery.bindValue(":name", entry.name);
        selectBikeIdQuery.bindValue(":type", entry.vehicleType);
        if (not selectBikeIdQuery.exec() || not selectBikeIdQuery.next()) {
            db.rollback();
            std::cout << __func__ << " rollback 2 " << std::endl;
            return false;
        }
        int bikeId = selectBikeIdQuery.value(0).toInt();

        if (not idToBike_.contains(bikeId)) {
            idToBike_.insert(bikeId, TrackedBike{.name = entry.name, .vehicleType = entry.vehicleType});
        }

        auto& locations = idToBike_[bikeId].locations;

        std::cout << __func__ << " updation update " << bikeId << std::endl;

        // no update if last position was the same
        if (not locations.empty() and locations.back().lat == entry.locations.back().lat and
            locations.back().lon == entry.locations.back().lon)
        {
            std::cout << __func__ << " no update " << bikeId << std::endl;
            continue;
        }

        std::cout << __func__ << " will update" << bikeId << std::endl;

        for (const auto& location : entry.locations)
        {
            insertPosQuery.bindValue(":lon", location.lon);
            insertPosQuery.bindValue(":lat", location.lat);
            insertPosQuery.bindValue(":updated", location.lastUpdated);
            insertPosQuery.bindValue(":bike_id", bikeId);
            if (not insertPosQuery.exec()) {
                db.rollback();
                std::cout << __func__ << " rollback 3 " << std::endl;
                return false;
            }
            std::cout << __func__ << " adding  " << bikeId << ", lon:" <<  location.lon << std::endl;

            idToBike_[bikeId].locations.push_back(location);
        }

    }

    return db.commit();
}


