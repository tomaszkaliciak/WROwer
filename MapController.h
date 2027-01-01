#pragma once

#include <QObject>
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
#include "BikeInfoDb.h"
#include "RoutesModel.h"

class MapController : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON

    Q_PROPERTY(RoutesModel* routesModel READ routesModel CONSTANT)

public:
    explicit MapController(QObject *parent = nullptr) : QObject(parent) {

        QObject::connect(
            &bikeInfo_, &BikeInfoDb::bikeLocationsUpdated,
            this, &MapController::onBikeLocationUpdate);

        bikeInfo_.startCollection();

    }



    RoutesModel* routesModel() {
        return &routesModel_;
    }

public slots:
    void onBikeLocationUpdate(const std::vector<std::pair<QString, std::vector<std::pair<double, double>>>>& rawRoutes) {
        routesModel_.setRoutes(rawRoutes);
    }

private:

    BikeInfoDb bikeInfo_;
    RoutesModel routesModel_;
};
