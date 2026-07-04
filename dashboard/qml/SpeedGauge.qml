import QtQuick 2.15

GaugeBase {
    id: root
    minValue: 0
    maxValue: 240
    value: vehicleData ? vehicleData.speed : 0
    unit: "km/h"
    label: "SPEED"
}
