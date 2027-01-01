#ifndef ROUTESMODEL_H
#define ROUTESMODEL_H

#include <QObject>
#include <QAbstractListModel>
#include <QGeoCoordinate>
#include <QVariantList>
#include <QString>
#include <vector>
#include <utility>
#include <QQmlEngine>

struct RouteData {
    QString name;
    QVariantList path;
};

class RoutesModel : public QAbstractListModel {
    Q_OBJECT
    QML_ELEMENT
public:
    enum Roles {
        NameRole = Qt::UserRole + 1,
        PathRole
    };

    explicit RoutesModel(QObject *parent = nullptr) : QAbstractListModel(parent) {}

    int rowCount(const QModelIndex &parent = QModelIndex()) const override {
        return parent.isValid() ? 0 : static_cast<int>(m_routes.size());
    }

    QVariant data(const QModelIndex &index, int role) const override {
        if (not index.isValid() or index.row() < 0 or index.row() >= rowCount())
            return {};

        const auto &route = m_routes[index.row()];
        switch (role) {
            case NameRole: return route.name;
            case PathRole: return route.path;
            default:       return {};
        }
    }

    QHash<int, QByteArray> roleNames() const override {
        return {
            { NameRole, "name" },
            { PathRole, "routePath" }
        };
    }

    void setRoutes(const std::vector<std::pair<QString, std::vector<std::pair<double, double>>>> &rawRoutes) {
        beginResetModel();
        m_routes.clear();
        m_routes.reserve(rawRoutes.size());

        for (const auto &[name, coords] : rawRoutes) {
            QVariantList geoPath;
            geoPath.reserve(static_cast<int>(coords.size()));

            for (const auto &[lon, lat] : coords) {
                geoPath.append(QVariant::fromValue(QGeoCoordinate(lat, lon)));
            }

            m_routes.push_back({ name, std::move(geoPath) });
        }
        endResetModel();
    }

private:
    std::vector<RouteData> m_routes;
};

#endif // ROUTESMODEL_H
