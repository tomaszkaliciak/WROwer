#ifndef MARKERCLUSTERMODEL_H
#define MARKERCLUSTERMODEL_H

#include <QQmlEngine>
#include <QAbstractListModel>
#include <QGeoCoordinate>
#include <QVariant>

struct ClusterPoint { QGeoCoordinate coord; QVariant data; };

class MarkerClusterModel : public QAbstractListModel
{
    Q_OBJECT
    QML_ELEMENT

public:
    enum Roles {
        Coordinate = Qt::UserRole + 1,
        Count,
        IsCluster
    };

    int rowCount(const QModelIndex &parent = QModelIndex()) const override;
    QVariant data(const QModelIndex &index, int role) const override;
    QHash<int, QByteArray> roleNames() const override;
    void setPoints(const std::vector<std::pair<QString, std::pair<double, double>>> &rawPoints);

    MarkerClusterModel();

private:
    std::vector<ClusterPoint> points_;
};

#endif // MARKERCLUSTERMODEL_H
