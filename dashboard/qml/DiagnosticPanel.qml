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

        ColumnLayout {
            anchors.fill: parent
            anchors.margins: 12
            spacing: 8

            // Title row
            RowLayout {
                Layout.fillWidth: true

                Text {
                    text: "OBD-II Diagnostics"
                    font.pixelSize: 15
                    font.bold: true
                    color: root.textColor
                }

                Item { Layout.fillWidth: true }

                // Status indicator
                Rectangle {
                    width: 10
                    height: 10
                    radius: 5
                    color: (vehicleData && vehicleData.canConnected) ? "#00b894" : "#ff4757"
                    anchors.verticalCenter: parent.verticalCenter
                }
                Text {
                    text: (vehicleData && vehicleData.canConnected) ? "CAN Online" : "CAN Offline"
                    font.pixelSize: 11
                    color: root.textColor
                    opacity: 0.7
                }
            }

            // Separator
            Rectangle {
                Layout.fillWidth: true
                height: 1
                color: root.textColor
                opacity: 0.15
            }

            // Action buttons row
            RowLayout {
                Layout.fillWidth: true
                spacing: 8

                // Read DTC button
                Rectangle {
                    width: 120
                    height: 32
                    radius: 6
                    color: btnDTC.containsMouse ? Qt.lighter(root.accentColor, 1.2) : root.accentColor

                    Text {
                        anchors.centerIn: parent
                        text: "Read DTC"
                        font.pixelSize: 12
                        font.bold: true
                        color: "#ffffff"
                    }

                    MouseArea {
                        id: btnDTC
                        anchors.fill: parent
                        hoverEnabled: true
                        cursorShape: Qt.PointingHandCursor
                        onClicked: {
                            if (obdManager) {
                                obdManager.requestDTC();
                                if (vehicleData) vehicleData.diagnosticActive = true;
                            }
                        }
                    }
                }

                // Read Coolant button
                Rectangle {
                    width: 120
                    height: 32
                    radius: 6
                    color: btnCoolant.containsMouse ? Qt.lighter("#0984e3", 1.2) : "#0984e3"

                    Text {
                        anchors.centerIn: parent
                        text: "Coolant Temp"
                        font.pixelSize: 12
                        font.bold: true
                        color: "#ffffff"
                    }

                    MouseArea {
                        id: btnCoolant
                        anchors.fill: parent
                        hoverEnabled: true
                        cursorShape: Qt.PointingHandCursor
                        onClicked: {
                            if (obdManager) obdManager.requestCoolantTemp();
                        }
                    }
                }

                // Read RPM button
                Rectangle {
                    width: 120
                    height: 32
                    radius: 6
                    color: btnRPM.containsMouse ? Qt.lighter("#6c5ce7", 1.2) : "#6c5ce7"

                    Text {
                        anchors.centerIn: parent
                        text: "Engine RPM"
                        font.pixelSize: 12
                        font.bold: true
                        color: "#ffffff"
                    }

                    MouseArea {
                        id: btnRPM
                        anchors.fill: parent
                        hoverEnabled: true
                        cursorShape: Qt.PointingHandCursor
                        onClicked: {
                            if (obdManager) obdManager.requestEngineRPM();
                        }
                    }
                }

                Item { Layout.fillWidth: true }

                // Clear button
                Rectangle {
                    width: 80
                    height: 32
                    radius: 6
                    color: btnClear.containsMouse ? Qt.lighter("#636e72", 1.2) : "#636e72"

                    Text {
                        anchors.centerIn: parent
                        text: "Clear"
                        font.pixelSize: 12
                        color: "#ffffff"
                    }

                    MouseArea {
                        id: btnClear
                        anchors.fill: parent
                        hoverEnabled: true
                        cursorShape: Qt.PointingHandCursor
                        onClicked: {
                            if (vehicleData) vehicleData.clearDtcCodes();
                        }
                    }
                }
            }

            // Results area
            RowLayout {
                Layout.fillWidth: true
                Layout.fillHeight: true
                spacing: 10

                // DTC List
                Rectangle {
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    radius: 6
                    color: Qt.rgba(0, 0, 0, 0.3)
                    border.color: Qt.rgba(1, 1, 1, 0.1)
                    border.width: 1

                    ColumnLayout {
                        anchors.fill: parent
                        anchors.margins: 8
                        spacing: 4

                        Text {
                            text: "DTC Fault Codes"
                            font.pixelSize: 12
                            font.bold: true
                            color: root.textColor
                            opacity: 0.8
                        }

                        // DTC count badge
                        Row {
                            spacing: 6
                            Rectangle {
                                width: 22
                                height: 22
                                radius: 11
                                color: (vehicleData && vehicleData.dtcCount > 0) ? "#ff4757" : "#00b894"

                                Text {
                                    anchors.centerIn: parent
                                    text: vehicleData ? vehicleData.dtcCount.toString() : "0"
                                    font.pixelSize: 11
                                    font.bold: true
                                    color: "#ffffff"
                                }
                            }
                            Text {
                                text: (vehicleData && vehicleData.dtcCount > 0) ? "fault(s) detected" : "no faults"
                                font.pixelSize: 11
                                color: root.textColor
                                opacity: 0.6
                                anchors.verticalCenter: parent.verticalCenter
                            }
                        }

                        // DTC code list
                        ListView {
                            id: dtcListView
                            Layout.fillWidth: true
                            Layout.fillHeight: true
                            clip: true
                            model: vehicleData ? vehicleData.dtcCodes : []

                            delegate: Rectangle {
                                width: dtcListView.width
                                height: 26
                                color: index % 2 === 0 ? Qt.rgba(1, 1, 1, 0.05) : "transparent"
                                radius: 3

                                Row {
                                    anchors.verticalCenter: parent.verticalCenter
                                    anchors.left: parent.left
                                    anchors.leftMargin: 6
                                    spacing: 8

                                    // DTC code
                                    Text {
                                        text: modelData
                                        font.pixelSize: 14
                                        font.bold: true
                                        font.family: "Courier New"
                                        color: "#ff4757"
                                    }

                                    // Category description
                                    Text {
                                        text: {
                                            if (!modelData) return "";
                                            var prefix = modelData.charAt(0);
                                            if (prefix === 'P') return "(Powertrain)";
                                            if (prefix === 'C') return "(Chassis)";
                                            if (prefix === 'B') return "(Body)";
                                            if (prefix === 'U') return "(Network)";
                                            return "";
                                        }
                                        font.pixelSize: 10
                                        color: root.textColor
                                        opacity: 0.5
                                        anchors.verticalCenter: parent.verticalCenter
                                    }
                                }
                            }

                            // Empty state
                            Text {
                                anchors.centerIn: parent
                                visible: dtcListView.count === 0
                                text: "No DTC data.\nClick 'Read DTC' to scan."
                                font.pixelSize: 12
                                color: root.textColor
                                opacity: 0.4
                                horizontalAlignment: Text.AlignHCenter
                            }
                        }
                    }
                }

                // Response log
                Rectangle {
                    Layout.preferredWidth: 220
                    Layout.fillHeight: true
                    radius: 6
                    color: Qt.rgba(0, 0, 0, 0.3)
                    border.color: Qt.rgba(1, 1, 1, 0.1)
                    border.width: 1

                    ColumnLayout {
                        anchors.fill: parent
                        anchors.margins: 8
                        spacing: 4

                        Text {
                            text: "Last Response"
                            font.pixelSize: 12
                            font.bold: true
                            color: root.textColor
                            opacity: 0.8
                        }

                        Text {
                            Layout.fillWidth: true
                            Layout.fillHeight: true
                            text: (vehicleData && vehicleData.lastObdResponse.length > 0)
                                  ? vehicleData.lastObdResponse
                                  : "No response yet"
                            font.pixelSize: 11
                            font.family: "Courier New"
                            color: root.textColor
                            opacity: (vehicleData && vehicleData.lastObdResponse.length > 0) ? 0.9 : 0.4
                            wrapMode: Text.Wrap
                            verticalAlignment: Text.AlignTop
                        }

                        // Protocol info
                        Rectangle {
                            Layout.fillWidth: true
                            height: 1
                            color: root.textColor
                            opacity: 0.1
                        }

                        Text {
                            Layout.fillWidth: true
                            text: "Protocol: ISO 15765-4 (CAN)\nRequest: 0x7DF → Response: 0x7E8\nModes: 03 (Read DTC)\n        01/05 (Coolant) 01/0C (RPM)"
                            font.pixelSize: 9
                            font.family: "Courier New"
                            color: root.textColor
                            opacity: 0.35
                            lineHeight: 1.4
                        }
                    }
                }
            }
        }
    }
}
