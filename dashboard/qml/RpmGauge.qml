import QtQuick 2.15

GaugeBase {
    id: root
    minValue: 0
    maxValue: 8000
    value: vehicleData ? vehicleData.rpm : 0
    unit: "rpm"
    label: "RPM"
    showRedZone: true
    redZoneStart: 6000
    redZoneEnd: 8000
}
