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

class MapController : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON
    Q_PROPERTY(QList<QGeoCoordinate> coordinates READ coordinates NOTIFY coordinatesChanged)

public:
    explicit MapController(QObject *parent = nullptr) : QObject(parent) {

        QObject::connect(
            &bikeInfo_, &BikeInfoDb::bikeLocationsUpdated,
            this, &MapController::onBikeLocationUpdate);

        bikeInfo_.startCollection();
    }

    QList<QGeoCoordinate> coordinates() const {
        return coordinates_;
    }

    Q_INVOKABLE void addCoordinate(double lat, double lon) {
        coordinates_.append(QGeoCoordinate(lat, lon));
        emit coordinatesChanged();
    }

signals:
    void coordinatesChanged();

public slots:
    void onBikeLocationUpdate( QList<QGeoCoordinate> cords) {
        coordinates_ = cords;
        emit coordinatesChanged();
    }

private:

    BikeInfoDb bikeInfo_;
    QList<QGeoCoordinate> coordinates_;

};
