import QtQuick 2.15
import QtQuick.Layouts 1.15

Item {
    id: root
    property color textColor: "#ffffff"
    property color accentColor: "#e94560"
    property color backgroundColor: "#1a1a2e"

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 10
        spacing: 12

        // 大字体车速
        Item {
            Layout.fillWidth: true
            Layout.preferredHeight: 120

            Column {
                anchors.centerIn: parent
                spacing: 2

                Text {
                    anchors.horizontalCenter: parent.horizontalCenter
                    text: vehicleData ? Math.round(vehicleData.speed).toString() : "0"
                    font.pixelSize: 72
                    font.bold: true
                    color: root.textColor
                }
                Text {
                    anchors.horizontalCenter: parent.horizontalCenter
                    text: "km/h"
                    font.pixelSize: 16
                    color: root.textColor
                    opacity: 0.6
                }
            }
        }

        // 水温条
        Item {
            Layout.fillWidth: true
            Layout.preferredHeight: 40

            RowLayout {
                anchors.fill: parent
                spacing: 10

                Text {
                    text: "水温"
                    font.pixelSize: 13
                    color: root.textColor
                    opacity: 0.8
                    Layout.preferredWidth: 40
                }

                Rectangle {
                    Layout.fillWidth: true
                    height: 12
                    radius: 6
                    color: "#333333"

                    Rectangle {
                        width: parent.width * Math.min(1, (vehicleData ? vehicleData.coolantTemp : 0) / 130)
                        height: parent.height
                        radius: 6
                        color: (vehicleData && vehicleData.coolantTemp > 100) ? "#ff4757" : "#00b894"

                        Behavior on width {
                            NumberAnimation { duration: 300 }
                        }
                    }
                }

                Text {
                    text: (vehicleData ? vehicleData.coolantTemp.toFixed(0) : "0") + "°C"
                    font.pixelSize: 13
                    color: (vehicleData && vehicleData.coolantTemp > 100) ? "#ff4757" : root.textColor
                    Layout.preferredWidth: 50
                    horizontalAlignment: Text.AlignRight
                }
            }
        }

        // 油量条
        Item {
            Layout.fillWidth: true
            Layout.preferredHeight: 40

            RowLayout {
                anchors.fill: parent
                spacing: 10

                Text {
                    text: "油量"
                    font.pixelSize: 13
                    color: root.textColor
                    opacity: 0.8
                    Layout.preferredWidth: 40
                }

                Rectangle {
                    Layout.fillWidth: true
                    height: 12
                    radius: 6
                    color: "#333333"

                    Rectangle {
                        width: parent.width * Math.min(1, (vehicleData ? vehicleData.fuelLevel : 0) / 100)
                        height: parent.height
                        radius: 6
                        color: (vehicleData && vehicleData.fuelLevel < 20) ? "#ff4757" : "#00b894"

                        Behavior on width {
                            NumberAnimation { duration: 300 }
                        }
                    }
                }

                Text {
                    text: (vehicleData ? vehicleData.fuelLevel.toFixed(0) : "0") + "%"
                    font.pixelSize: 13
                    color: (vehicleData && vehicleData.fuelLevel < 20) ? "#ff4757" : root.textColor
                    Layout.preferredWidth: 50
                    horizontalAlignment: Text.AlignRight
                }
            }
        }

        // CAN 连接状态
        Item {
            Layout.fillWidth: true
            Layout.preferredHeight: 30

            Row {
                anchors.centerIn: parent
                spacing: 8

                Rectangle {
                    width: 12
                    height: 12
                    radius: 6
                    color: (vehicleData && vehicleData.canConnected) ? "#00b894" : "#ff4757"
                    anchors.verticalCenter: parent.verticalCenter

                    SequentialAnimation on opacity {
                        running: !(vehicleData && vehicleData.canConnected)
                        loops: Animation.Infinite
                        NumberAnimation { to: 0.3; duration: 500 }
                        NumberAnimation { to: 1.0; duration: 500 }
                    }
                }

                Text {
                    text: (vehicleData && vehicleData.canConnected) ? "CAN 已连接" : "CAN 未连接"
                    font.pixelSize: 13
                    color: root.textColor
                    anchors.verticalCenter: parent.verticalCenter
                }
            }
        }

        Item { Layout.fillHeight: true }
    }
}
