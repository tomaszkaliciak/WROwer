#ifndef BIKEINFODB_H
#define BIKEINFODB_H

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

struct LocationSnapshot {
    double lat;
    double lon;
    qint64 lastUpdated;
};

struct TrackedBike {
    QString name;
    QString vehicleType;
    QVector<LocationSnapshot> locations;
};

class BikeInfoDb : public QObject
{
    Q_OBJECT

public:
    explicit BikeInfoDb(QObject *parent = nullptr) : QObject(parent) {}

    void startCollection();
    void createTablesInDb();
    void openDb();
    void loadCache();
    bool addBikeEntries(const QVector<TrackedBike>& entries);
    void parseNetworkQueryResult(QNetworkReply* networkReply);
    void fetchBikes();
    void startPolling();

    private : QNetworkAccessManager manager_;
    QHash<int, TrackedBike> idToBike_;

signals:
    void bikeRouteUpdated(const std::vector<std::pair<QString, std::vector<std::pair<double, double>>>> rawRoutes);
    void bikeLocationUpdated(const std::vector<std::pair<QString, std::pair<double, double>>> rawPoints);
};

#endif // BIKEINFODB_H
