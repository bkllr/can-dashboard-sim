import QtQuick 2.15
import QtQuick.Layouts 1.15

Item {
    id: root
    property color textColor: "#ffffff"
    property color accentColor: "#e94560"

    Rectangle {
        anchors.fill: parent
        color: Qt.rgba(0, 0, 0, 0.4)
        radius: 8

        GridLayout {
            anchors.fill: parent
            anchors.margins: 15
            columns: 2
            rowSpacing: 15
            columnSpacing: 20

            // 帧计数
            Column {
                spacing: 4
                Text {
                    text: "帧计数"
                    font.pixelSize: 12
                    color: root.textColor
                    opacity: 0.6
                }
                Text {
                    text: vehicleData ? vehicleData.frameCount.toString() : "0"
                    font.pixelSize: 22
                    font.bold: true
                    color: root.textColor
                }
            }

            // 帧率
            Column {
                spacing: 4
                Text {
                    text: "帧率"
                    font.pixelSize: 12
                    color: root.textColor
                    opacity: 0.6
                }
                Text {
                    text: (vehicleData ? vehicleData.frameRate.toFixed(1) : "0.0") + " fps"
                    font.pixelSize: 22
                    font.bold: true
                    color: root.accentColor
                }
            }

            // 错误数
            Column {
                spacing: 4
                Text {
                    text: "错误数"
                    font.pixelSize: 12
                    color: root.textColor
                    opacity: 0.6
                }
                Text {
                    text: vehicleData ? vehicleData.errorCount.toString() : "0"
                    font.pixelSize: 22
                    font.bold: true
                    color: (vehicleData && vehicleData.errorCount > 0) ? "#ff4757" : root.textColor
                }
            }

            // 总线负载
            Column {
                spacing: 4
                Text {
                    text: "总线负载"
                    font.pixelSize: 12
                    color: root.textColor
                    opacity: 0.6
                }
                Text {
                    text: (vehicleData ? vehicleData.busLoad.toFixed(1) : "0.0") + "%"
                    font.pixelSize: 22
                    font.bold: true
                    color: (vehicleData && vehicleData.busLoad > 80) ? "#ff4757" : root.accentColor
                }
            }
        }
    }
}
