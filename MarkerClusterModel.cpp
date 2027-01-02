#include "MarkerClusterModel.h"

MarkerClusterModel::MarkerClusterModel() {}

int MarkerClusterModel::rowCount(const QModelIndex &parent) const  {
    return parent.isValid() ? 0 : static_cast<int>(points_.size());
}

QVariant MarkerClusterModel::data(const QModelIndex &index, int role) const  {
    if (not index.isValid() or index.row() < 0 or index.row() >= rowCount())
        return {};

    const auto &point = points_[index.row()];
    switch (role) {
    case Coordinate: return QVariant::fromValue(point.coord);
    case Count: return 1;
    case IsCluster: return false;
    default:       return {};
    }
}

QHash<int, QByteArray> MarkerClusterModel::roleNames() const  {
    return {
        { Coordinate, "coordinate" },
        { Count, "count" },
        { IsCluster, "isCluster" }
    };
}

void MarkerClusterModel::setPoints(const std::vector<std::pair<QString, std::pair<double, double>>> &rawPoints) {
    beginResetModel();
    points_.clear();
    points_.reserve(rawPoints.size());

    for (const auto &[name, coords] : rawPoints) {
        const auto &[lon, lat] =  coords;
        points_.push_back({.coord = QGeoCoordinate(lat, lon), .data = name});
    }
    endResetModel();
}
