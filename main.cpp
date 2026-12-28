#include <QGuiApplication>
#include <QQmlApplicationEngine>
#include <QNetworkRequest>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QJsonDocument>
#include <iostream>

int main(int argc, char *argv[])
{
    QGuiApplication app(argc, argv);

    QQmlApplicationEngine engine;
    QObject::connect(
        &engine,
        &QQmlApplicationEngine::objectCreationFailed,
        &app,
        []() { QCoreApplication::exit(-1); },
        Qt::QueuedConnection);
    engine.loadFromModule("Wrower", "Main");

    QNetworkRequest request {QUrl{"https://gbfs.nextbike.net/maps/gbfs/v2/nextbike_pl/pl/station_status.json"}};
    request.setHeader(QNetworkRequest::UserAgentHeader, "QtHttpClient/1.0");

    QNetworkAccessManager manager;
    QNetworkReply *reply = manager.get(request);

    QObject::connect(reply, &QNetworkReply::finished, &app, [reply]() {
        if (reply->error() == QNetworkReply::NoError) {
            QJsonDocument doc = QJsonDocument::fromJson(reply->readAll());
            std::cout << doc.toJson(QJsonDocument::Indented).toStdString() << std::endl;
        } else {
            std::cerr << "HTTP GET failed: " << reply->errorString().toStdString() << std::endl;
        }

        reply->deleteLater();
    });

    return app.exec();
}
