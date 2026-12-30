#ifndef BIKEINFO_H
#define BIKEINFO_H

#include <QGeoCoordinate>
#include <QList>
#include <QQmlEngine>
#include <QNetworkRequest>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <QSqlDatabase>
#include <QSqlQuery>
#include <QSqlError>
#include <QHash>
#include <QPair>
#include <QVector>


struct BikeLocationEntry {
    QString name;
    double lat;
    double lon;
    QString vehicleType;
    qint64 lastUpdated;
};

class BikeInfo : public QObject
{
    Q_OBJECT

public:
    explicit BikeInfo(QObject *parent = nullptr) : QObject(parent) {}

    void startCollection();
    void createTablesInDb();
    void openDb();
    void loadCache();
    bool addBikeEntries(const QVector<BikeLocationEntry>& entries);

private:
    QNetworkAccessManager manager_;
    QHash<QPair<QString, QString>, int> bikeIdCache_;

signals:
    void bikeLocationsUpdated(QList<QGeoCoordinate> cords);
};

#endif // BIKEINFO_H
