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
#include <iostream>

class MapController : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON
    Q_PROPERTY(QList<QGeoCoordinate> coordinates READ coordinates NOTIFY coordinatesChanged)

public:
    explicit MapController(QObject *parent = nullptr) : QObject(parent) {


        QNetworkRequest request {QUrl{"https://gbfs.nextbike.net/maps/gbfs/v2/nextbike_pl/pl/free_bike_status.json"}};
        request.setHeader(QNetworkRequest::UserAgentHeader, "QtHttpClient/1.0");

        QNetworkReply *reply = manager_.get(request);

        QObject::connect(reply, &QNetworkReply::finished, this, [this, reply]() {
            if (reply->error() == QNetworkReply::NoError) {
                QJsonDocument doc = QJsonDocument::fromJson(reply->readAll());
                QJsonObject json = doc.object();
                QJsonValueRef data = json["data"];
                QJsonArray bikes = data.toObject()["bikes"].toArray();

                for (const auto& elem : bikes)
                {
                    const auto elemObject = elem.toObject();
                    const auto lat = elemObject["lat"].toDouble();
                    const auto lon = elemObject["lon"].toDouble();

                    coordinates_.emplace_back(lat, lon);
                }
                emit coordinatesChanged();

                std::cout << doc.toJson(QJsonDocument::Indented).toStdString() << std::endl;
            } else {
                std::cerr << "HTTP GET failed: " << reply->errorString().toStdString() << std::endl;
            }

            reply->deleteLater();
        });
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

private:
    QList<QGeoCoordinate> coordinates_;
    QNetworkAccessManager manager_;

};
