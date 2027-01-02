import QtQuick
import QtLocation
import QtPositioning

Window {
    width: 512
    height: 512
    visible: true
    title: map.center + " zoom " + map.zoomLevel.toFixed(3)
           + " min " + map.minimumZoomLevel + " max " + map.maximumZoomLevel

    Plugin {
        id: mapPlugin
        name: "osm"
        PluginParameter {
            name: "osm.mapping.providersrepository.disabled"
            value: "true"
        }
        PluginParameter {
            name: "osm.mapping.custom.host"
            value: "https://tile.openstreetmap.org/%z/%x/%y.png"
        }
        PluginParameter {
            name: "osm.useragent"
            value: "Mozilla/5.0 (QtLocation WrowerApp)"
        }
    }

    Map {
        id: map
        anchors.fill: parent
        plugin: mapPlugin
        center: QtPositioning.coordinate(51.11, 17.04) // Wrocław
        zoomLevel: 14
        property geoCoordinate startCentroid

        function selectFreeMap() {
            for (var i = 0; i < supportedMapTypes.length; i++) {
                if (supportedMapTypes[i].style === MapType.CustomMap) {
                    activeMapType = supportedMapTypes[i]
                    break
                }
            }
        }

        Component.onCompleted: selectFreeMap()
        onSupportedMapTypesChanged: selectFreeMap()

        MapItemView {
            model: MapController.routesModel

            delegate: MapPolyline {
                line.width: 4
                line.color: "#1e88e5"
                path: model.routePath
            }
        }

        MapItemView {
            model: MapController.routesModel

            delegate: MapQuickItem {
                coordinate: model.routePath.length > 0 ? model.routePath[0] : QtPositioning.coordinate()
                anchorPoint.x: label.width / 2
                anchorPoint.y: label.height / 2

                sourceItem: Rectangle {
                    id: label
                    width: txt.implicitWidth
                    height: txt.implicitHeight
                    color: "white"
                    border.color: "#D2042D"
                    radius: 5

                    Text {
                        id: txt
                        anchors.centerIn: parent
                        text: "*S*"
                    }
                }

            }
        }

        MapItemView {
            model: MapController.routesModel

            delegate: MapQuickItem {
                coordinate: model.routePath.length > 0 ? model.routePath[model.routePath.length - 1]  : QtPositioning.coordinate()
                anchorPoint.x: label2.width / 2
                anchorPoint.y: label2.height / 2

                sourceItem: Rectangle {
                    id: label2
                    width: txt2.implicitWidth
                    height: txt2.implicitHeight
                    color: "white"
                    border.color: "#D2042D"
                    radius: 5

                    Text {
                        id: txt2
                        anchors.centerIn: parent
                        text: "*E*"
                    }
                }

            }
        }

        MapItemView {
            model: MapController.markerClusterModel

            delegate: MapQuickItem {
                coordinate: model.coordinate
                anchorPoint.x: label3.width / 2
                anchorPoint.y: label3.height / 2

                sourceItem: Rectangle {
                    id: label3
                    width: txt3.implicitWidth
                    height: txt3.implicitHeight
                    color: "white"
                    border.color: "#D2042D"
                    radius: 1

                    Text {
                        id: txt3
                        anchors.centerIn: parent
                        text: "*R*"
                    }
                }

            }
        }

        // MapItemView {
        //     model: MapController.routesModel

        //     delegate: MapQuickItem {
        //         coordinate: model.routePath.length > 0 ? model.routePath[0] : QtPositioning.coordinate()
        //         anchorPoint.x: label.width
        //         anchorPoint.y: label.height

        //         sourceItem: Rectangle {
        //             id: label
        //             width: txt.implicitWidth
        //             height: txt.implicitHeight
        //             color: "white"
        //             border.color: "#1e88e5"
        //             radius: 1

        //             Text {
        //                 id: txt
        //                 anchors.centerIn: parent
        //                 text: model.name
        //             }
        //         }
        //     }
        // }

        PinchHandler {
            id: pinch
            target: null
            onActiveChanged: if (active) {
                map.startCentroid = map.toCoordinate(pinch.centroid.position, false)
            }
            onScaleChanged: (delta) => {
                map.zoomLevel += Math.log2(delta)
                map.alignCoordinateToPoint(map.startCentroid, pinch.centroid.position)
            }
            onRotationChanged: (delta) => {
                map.bearing -= delta
                map.alignCoordinateToPoint(map.startCentroid, pinch.centroid.position)
            }
            grabPermissions: PointerHandler.TakeOverForbidden
        }
        WheelHandler {
            id: wheel
            acceptedDevices: PointerDevice.Mouse | PointerDevice.TouchPad
            rotationScale: 1/120
            property: "zoomLevel"
        }
        DragHandler {
            id: drag
            target: null
            onTranslationChanged: (delta) => map.pan(-delta.x, -delta.y)
        }
        Shortcut {
            enabled: map.zoomLevel < map.maximumZoomLevel
            sequence: StandardKey.ZoomIn
            onActivated: map.zoomLevel = Math.round(map.zoomLevel + 1)
        }
        Shortcut {
            enabled: map.zoomLevel > map.minimumZoomLevel
            sequence: StandardKey.ZoomOut
            onActivated: map.zoomLevel = Math.round(map.zoomLevel - 1)
        }
    }
}
