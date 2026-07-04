import QtQuick 2.15
import QtQuick.Layouts 1.15

Item {
    id: root
    property color textColor: "#ffffff"
    property color backgroundColor: "#1a1a2e"

    Rectangle {
        anchors.fill: parent
        color: Qt.rgba(0, 0, 0, 0.4)
        radius: 8

        ColumnLayout {
            anchors.fill: parent
            anchors.margins: 10
            spacing: 5

            // 标题
            Text {
                text: "CAN Data Log"
                font.pixelSize: 14
                font.bold: true
                color: root.textColor
                Layout.fillWidth: true
            }

            Rectangle {
                Layout.fillWidth: true
                height: 1
                color: root.textColor
                opacity: 0.2
            }

            // 日志列表
            ListView {
                id: logListView
                Layout.fillWidth: true
                Layout.fillHeight: true
                clip: true
                model: vehicleData ? vehicleData.logEntries : []

                delegate: Text {
                    width: logListView.width
                    text: modelData
                    font.pixelSize: 11
                    font.family: "Courier New"
                    color: root.textColor
                    opacity: 0.85
                    elide: Text.ElideRight
                }

                onCountChanged: {
                    if (count > 0)
                        positionViewAtEnd();
                }
            }
        }
    }
}
