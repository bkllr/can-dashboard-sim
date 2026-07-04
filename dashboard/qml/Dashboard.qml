import QtQuick 2.15
import QtQuick.Controls 2.15
import QtQuick.Layouts 1.15
import QtQuick.Window 2.15

Window {
    id: window
    width: 1280
    height: 720
    visible: true
    title: "Virtual Automotive Cluster"
    color: theme.backgroundColor

    ThemeManager { id: theme }

    // 主布局
    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 10
        spacing: 8

        // 顶部: 主题切换按钮 (右上角)
        Item {
            Layout.fillWidth: true
            Layout.preferredHeight: 36

            Rectangle {
                anchors.right: parent.right
                anchors.verticalCenter: parent.verticalCenter
                width: 100
                height: 32
                radius: 16
                color: theme.accentColor

                Text {
                    anchors.centerIn: parent
                    text: theme.isSportMode ? "SPORT" : "ECO"
                    font.pixelSize: 13
                    font.bold: true
                    font.letterSpacing: 2
                    color: "#ffffff"
                }

                MouseArea {
                    anchors.fill: parent
                    cursorShape: Qt.PointingHandCursor
                    onClicked: theme.isSportMode = !theme.isSportMode
                }
            }

            // 标题
            Text {
                anchors.left: parent.left
                anchors.verticalCenter: parent.verticalCenter
                text: "VIRTUAL CLUSTER"
                font.pixelSize: 14
                font.bold: true
                font.letterSpacing: 3
                color: theme.textColor
                opacity: 0.5
            }
        }

        // 中间区域: 三个仪表盘
        RowLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            Layout.preferredHeight: 320
            spacing: 10

            // 左: SpeedGauge
            SpeedGauge {
                Layout.fillWidth: true
                Layout.fillHeight: true
                Layout.preferredWidth: 1
                gaugeColor: theme.gaugeColor
                needleColor: theme.needleColor
                textColor: theme.textColor
                backgroundColor: theme.backgroundColor
            }

            // 中: InfoPanel
            InfoPanel {
                Layout.fillWidth: true
                Layout.fillHeight: true
                Layout.preferredWidth: 1
                textColor: theme.textColor
                accentColor: theme.accentColor
                backgroundColor: theme.backgroundColor
            }

            // 右: RpmGauge
            RpmGauge {
                Layout.fillWidth: true
                Layout.fillHeight: true
                Layout.preferredWidth: 1
                gaugeColor: theme.gaugeColor
                needleColor: theme.needleColor
                textColor: theme.textColor
                backgroundColor: theme.backgroundColor
            }
        }

        // IndicatorBar
        IndicatorBar {
            Layout.fillWidth: true
            Layout.preferredHeight: 50
            textColor: theme.textColor
            accentColor: theme.accentColor
        }

        // 底部tab区域
        Item {
            Layout.fillWidth: true
            Layout.fillHeight: true
            Layout.preferredHeight: 200

            // Tab 按钮
            Row {
                id: tabBar
                anchors.top: parent.top
                anchors.horizontalCenter: parent.horizontalCenter
                spacing: 5
                z: 1

                Repeater {
                    model: ["数据日志", "信号图表", "统计信息", "OBD-II 诊断"]

                    Rectangle {
                        width: 100
                        height: 28
                        radius: 4
                        color: tabStack.currentIndex === index ? theme.accentColor : Qt.rgba(1, 1, 1, 0.1)

                        Text {
                            anchors.centerIn: parent
                            text: modelData
                            font.pixelSize: 12
                            color: tabStack.currentIndex === index ? "#ffffff" : theme.textColor
                            opacity: tabStack.currentIndex === index ? 1.0 : 0.6
                        }

                        MouseArea {
                            anchors.fill: parent
                            cursorShape: Qt.PointingHandCursor
                            onClicked: tabStack.currentIndex = index
                        }
                    }
                }
            }

            // StackLayout 切换内容
            StackLayout {
                id: tabStack
                anchors.top: tabBar.bottom
                anchors.topMargin: 5
                anchors.left: parent.left
                anchors.right: parent.right
                anchors.bottom: parent.bottom
                currentIndex: 0

                DataLogger {
                    textColor: theme.textColor
                    backgroundColor: theme.backgroundColor
                }

                SignalChart {
                    textColor: theme.textColor
                    accentColor: theme.accentColor
                    gaugeColor: theme.gaugeColor
                }

                StatsPanel {
                    textColor: theme.textColor
                    accentColor: theme.accentColor
                }

                DiagnosticPanel {
                    textColor: theme.textColor
                    accentColor: theme.accentColor
                }
            }
        }
    }
}
