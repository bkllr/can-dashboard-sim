import QtQuick 2.15
import QtQuick.Layouts 1.15

Item {
    id: root
    property color textColor: "#ffffff"
    property color accentColor: "#e94560"
    property color gaugeColor: "#e94560"
    property bool showSpeed: true

    Rectangle {
        anchors.fill: parent
        color: Qt.rgba(0, 0, 0, 0.4)
        radius: 8

        ColumnLayout {
            anchors.fill: parent
            anchors.margins: 10
            spacing: 5

            // 标题和切换按钮
            RowLayout {
                Layout.fillWidth: true

                Text {
                    text: root.showSpeed ? "Vehicle Speed (km/h)" : "Engine RPM"
                    font.pixelSize: 14
                    font.bold: true
                    color: root.textColor
                }

                Item { Layout.fillWidth: true }

                Rectangle {
                    width: 70
                    height: 24
                    radius: 4
                    color: root.accentColor
                    opacity: 0.8

                    Text {
                        anchors.centerIn: parent
                        text: root.showSpeed ? "RPM" : "Speed"
                        font.pixelSize: 11
                        color: "#ffffff"
                    }

                    MouseArea {
                        anchors.fill: parent
                        onClicked: root.showSpeed = !root.showSpeed
                    }
                }
            }

            // Canvas chart
            Canvas {
                id: chartCanvas
                Layout.fillWidth: true
                Layout.fillHeight: true

                property var dataPoints: []

                Timer {
                    id: refreshTimer
                    interval: 100
                    repeat: true
                    running: true
                    onTriggered: {
                        if (vehicleData) {
                            if (root.showSpeed) {
                                chartCanvas.dataPoints = vehicleData.getSpeedHistory();
                            } else {
                                chartCanvas.dataPoints = vehicleData.getRpmHistory();
                            }
                        }
                        chartCanvas.requestPaint();
                    }
                }

                onPaint: {
                    var ctx = getContext("2d");
                    ctx.reset();

                    var w = width;
                    var h = height;
                    var padding = 5;
                    var plotW = w - padding * 2;
                    var plotH = h - padding * 2;

                    // Grid
                    ctx.strokeStyle = Qt.rgba(1, 1, 1, 0.1);
                    ctx.lineWidth = 1;
                    for (var gy = 0; gy <= 4; gy++) {
                        var yy = padding + plotH * gy / 4;
                        ctx.beginPath();
                        ctx.moveTo(padding, yy);
                        ctx.lineTo(padding + plotW, yy);
                        ctx.stroke();
                    }
                    for (var gx = 0; gx <= 10; gx++) {
                        var xx = padding + plotW * gx / 10;
                        ctx.beginPath();
                        ctx.moveTo(xx, padding);
                        ctx.lineTo(xx, padding + plotH);
                        ctx.stroke();
                    }

                    // Data
                    var data = chartCanvas.dataPoints;
                    if (!data || data.length < 2) return;

                    // Find min/max
                    var minVal = data[0];
                    var maxVal = data[0];
                    for (var i = 1; i < data.length; i++) {
                        if (data[i] < minVal) minVal = data[i];
                        if (data[i] > maxVal) maxVal = data[i];
                    }
                    // Add padding to range
                    var range = maxVal - minVal;
                    if (range < 1) range = 1;
                    minVal -= range * 0.1;
                    maxVal += range * 0.1;
                    range = maxVal - minVal;

                    // Draw line
                    ctx.beginPath();
                    ctx.strokeStyle = root.gaugeColor;
                    ctx.lineWidth = 2;
                    ctx.lineJoin = "round";

                    for (var j = 0; j < data.length; j++) {
                        var px = padding + (plotW * j / (data.length - 1));
                        var py = padding + plotH - (plotH * (data[j] - minVal) / range);
                        if (j === 0)
                            ctx.moveTo(px, py);
                        else
                            ctx.lineTo(px, py);
                    }
                    ctx.stroke();

                    // Y-axis labels
                    ctx.fillStyle = Qt.rgba(1, 1, 1, 0.5);
                    ctx.font = "10px sans-serif";
                    ctx.fillText(maxVal.toFixed(0), padding + 2, padding + 12);
                    ctx.fillText(minVal.toFixed(0), padding + 2, padding + plotH - 2);
                }
            }
        }
    }
}
