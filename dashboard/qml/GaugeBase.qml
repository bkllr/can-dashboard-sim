import QtQuick 2.15

Item {
    id: root
    width: 300
    height: 300

    property double value: 0
    property double minValue: 0
    property double maxValue: 240
    property string unit: ""
    property string label: ""
    property color gaugeColor: "#e94560"
    property color needleColor: "#ff6b6b"
    property color textColor: "#ffffff"
    property color backgroundColor: "#1a1a2e"
    property bool showRedZone: false
    property double redZoneStart: 0
    property double redZoneEnd: 0

    onValueChanged: canvas.requestPaint()
    onGaugeColorChanged: canvas.requestPaint()

    Canvas {
        id: canvas
        anchors.fill: parent
        antialiasing: true

        onPaint: {
            var ctx = getContext("2d");
            ctx.reset();

            var centerX = width / 2;
            var centerY = height / 2;
            var radius = Math.min(width, height) / 2 - 20;
            var startAngle = (135 * Math.PI) / 180;   // -135° from top → 135° in canvas coords
            var endAngle = (45 * Math.PI) / 180;      // +135° from top → 45° in canvas coords (going clockwise through bottom)
            var totalAngle = (270 * Math.PI) / 180;

            // Background arc
            ctx.beginPath();
            ctx.arc(centerX, centerY, radius, startAngle, startAngle + totalAngle);
            ctx.strokeStyle = "#333333";
            ctx.lineWidth = 15;
            ctx.lineCap = "round";
            ctx.stroke();

            // Red zone (if enabled)
            if (root.showRedZone) {
                var redStartRatio = (root.redZoneStart - root.minValue) / (root.maxValue - root.minValue);
                var redEndRatio = (root.redZoneEnd - root.minValue) / (root.maxValue - root.minValue);
                var redStartAngle = startAngle + totalAngle * redStartRatio;
                var redEndAngle = startAngle + totalAngle * redEndRatio;
                ctx.beginPath();
                ctx.arc(centerX, centerY, radius, redStartAngle, redEndAngle);
                ctx.strokeStyle = "#ff0000";
                ctx.lineWidth = 15;
                ctx.lineCap = "round";
                ctx.stroke();
            }

            // Value arc (foreground)
            var valueRatio = Math.max(0, Math.min(1, (root.value - root.minValue) / (root.maxValue - root.minValue)));
            if (valueRatio > 0) {
                var valueEndAngle = startAngle + totalAngle * valueRatio;
                ctx.beginPath();
                ctx.arc(centerX, centerY, radius, startAngle, valueEndAngle);
                ctx.strokeStyle = root.gaugeColor;
                ctx.lineWidth = 15;
                ctx.lineCap = "round";
                ctx.stroke();
            }

            // Major tick marks
            var majorTicks = 8;
            for (var i = 0; i <= majorTicks; i++) {
                var tickAngle = startAngle + (totalAngle * i / majorTicks);
                var innerRadius = radius - 25;
                var outerRadius = radius - 10;
                var x1 = centerX + innerRadius * Math.cos(tickAngle);
                var y1 = centerY + innerRadius * Math.sin(tickAngle);
                var x2 = centerX + outerRadius * Math.cos(tickAngle);
                var y2 = centerY + outerRadius * Math.sin(tickAngle);
                ctx.beginPath();
                ctx.moveTo(x1, y1);
                ctx.lineTo(x2, y2);
                ctx.strokeStyle = root.textColor;
                ctx.lineWidth = 2;
                ctx.lineCap = "butt";
                ctx.stroke();
            }

            // Minor tick marks
            var minorTicks = majorTicks * 4;
            for (var j = 0; j <= minorTicks; j++) {
                if (j % 4 === 0) continue; // skip major tick positions
                var minorAngle = startAngle + (totalAngle * j / minorTicks);
                var minorInner = radius - 18;
                var minorOuter = radius - 10;
                var mx1 = centerX + minorInner * Math.cos(minorAngle);
                var my1 = centerY + minorInner * Math.sin(minorAngle);
                var mx2 = centerX + minorOuter * Math.cos(minorAngle);
                var my2 = centerY + minorOuter * Math.sin(minorAngle);
                ctx.beginPath();
                ctx.moveTo(mx1, my1);
                ctx.lineTo(mx2, my2);
                ctx.strokeStyle = Qt.rgba(root.textColor.r, root.textColor.g, root.textColor.b, 0.5);
                ctx.lineWidth = 1;
                ctx.lineCap = "butt";
                ctx.stroke();
            }
        }
    }

    // Needle
    Item {
        id: needleContainer
        anchors.centerIn: parent
        width: parent.width
        height: parent.height

        rotation: {
            var ratio = (root.value - root.minValue) / (root.maxValue - root.minValue);
            ratio = Math.max(0, Math.min(1, ratio));
            return -135 + ratio * 270;
        }

        Behavior on rotation {
            NumberAnimation { duration: 300; easing.type: Easing.OutQuad }
        }

        Rectangle {
            width: 3
            height: parent.height / 2 - 30
            color: root.needleColor
            anchors.horizontalCenter: parent.horizontalCenter
            anchors.bottom: parent.verticalCenter
            antialiasing: true
            radius: 1.5
        }
    }

    // Center circle
    Rectangle {
        width: 16
        height: 16
        radius: 8
        color: root.needleColor
        anchors.centerIn: parent
    }

    // Center value text
    Text {
        anchors.horizontalCenter: parent.horizontalCenter
        anchors.top: parent.verticalCenter
        anchors.topMargin: 30
        text: Math.round(root.value).toString()
        font.pixelSize: 36
        font.bold: true
        color: root.textColor
    }

    // Unit text
    Text {
        anchors.horizontalCenter: parent.horizontalCenter
        anchors.top: parent.verticalCenter
        anchors.topMargin: 70
        text: root.unit
        font.pixelSize: 14
        color: root.textColor
        opacity: 0.7
    }

    // Label text
    Text {
        anchors.horizontalCenter: parent.horizontalCenter
        anchors.bottom: parent.bottom
        anchors.bottomMargin: 15
        text: root.label
        font.pixelSize: 12
        font.letterSpacing: 2
        color: root.textColor
        opacity: 0.5
    }
}
