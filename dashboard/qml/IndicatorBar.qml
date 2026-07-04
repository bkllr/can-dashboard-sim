import QtQuick 2.15
import QtQuick.Layouts 1.15

Item {
    id: root
    property color textColor: "#ffffff"
    property color accentColor: "#e94560"
    height: 50

    Rectangle {
        anchors.fill: parent
        color: "transparent"
    }

    Row {
        anchors.centerIn: parent
        spacing: 12

        // 左转向灯
        Rectangle {
            width: 44
            height: 36
            radius: 6
            color: "#2d3436"
            border.color: "#00b894"
            border.width: 1
            opacity: (vehicleData && vehicleData.leftTurnSignal) ? 1.0 : 0.3

            SequentialAnimation on opacity {
                running: vehicleData ? vehicleData.leftTurnSignal : false
                loops: Animation.Infinite
                NumberAnimation { to: 1.0; duration: 250 }
                NumberAnimation { to: 0.3; duration: 250 }
            }

            Text {
                anchors.centerIn: parent
                text: "\u2190"
                font.pixelSize: 18
                color: "#00b894"
            }
        }

        // 右转向灯
        Rectangle {
            width: 44
            height: 36
            radius: 6
            color: "#2d3436"
            border.color: "#00b894"
            border.width: 1
            opacity: (vehicleData && vehicleData.rightTurnSignal) ? 1.0 : 0.3

            SequentialAnimation on opacity {
                running: vehicleData ? vehicleData.rightTurnSignal : false
                loops: Animation.Infinite
                NumberAnimation { to: 1.0; duration: 250 }
                NumberAnimation { to: 0.3; duration: 250 }
            }

            Text {
                anchors.centerIn: parent
                text: "\u2192"
                font.pixelSize: 18
                color: "#00b894"
            }
        }

        // 远光灯
        Rectangle {
            width: 44
            height: 36
            radius: 6
            color: "#2d3436"
            border.color: "#0984e3"
            border.width: 1
            opacity: (vehicleData && vehicleData.highBeam) ? 1.0 : 0.3

            Text {
                anchors.centerIn: parent
                text: "\u2299"
                font.pixelSize: 18
                color: "#0984e3"
            }
        }

        // 近光灯
        Rectangle {
            width: 44
            height: 36
            radius: 6
            color: "#2d3436"
            border.color: "#0984e3"
            border.width: 1
            opacity: (vehicleData && vehicleData.lowBeam) ? 1.0 : 0.3

            Text {
                anchors.centerIn: parent
                text: "\u25d0"
                font.pixelSize: 18
                color: "#0984e3"
            }
        }

        // ABS 故障灯
        Rectangle {
            width: 44
            height: 36
            radius: 6
            color: "#2d3436"
            border.color: "#ff4757"
            border.width: 1
            opacity: (vehicleData && vehicleData.absFault) ? 1.0 : 0.3

            Text {
                anchors.centerIn: parent
                text: "ABS"
                font.pixelSize: 11
                font.bold: true
                color: "#ff4757"
            }
        }

        // 安全带警告灯
        Rectangle {
            width: 44
            height: 36
            radius: 6
            color: "#2d3436"
            border.color: "#ff4757"
            border.width: 1
            opacity: (vehicleData && vehicleData.seatBeltWarning) ? 1.0 : 0.3

            Text {
                anchors.centerIn: parent
                text: "\u26a0"
                font.pixelSize: 18
                color: "#ff4757"
            }
        }

        // 手刹指示灯
        Rectangle {
            width: 44
            height: 36
            radius: 6
            color: "#2d3436"
            border.color: "#e17055"
            border.width: 1
            opacity: (vehicleData && vehicleData.parkingBrake) ? 1.0 : 0.3

            Text {
                anchors.centerIn: parent
                text: "P"
                font.pixelSize: 16
                font.bold: true
                color: "#e17055"
            }
        }

        // 车门指示灯
        Rectangle {
            width: 44
            height: 36
            radius: 6
            color: "#2d3436"
            border.color: "#fdcb6e"
            border.width: 1
            opacity: (vehicleData && vehicleData.doorOpen) ? 1.0 : 0.3

            Text {
                anchors.centerIn: parent
                text: "\ud83d\udecb"
                font.pixelSize: 16
                color: "#fdcb6e"
            }
        }
    }
}
