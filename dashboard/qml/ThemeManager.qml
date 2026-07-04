import QtQuick 2.15

QtObject {
    property bool isSportMode: true

    // Sport 模式颜色
    readonly property color sportBg: "#1a1a2e"
    readonly property color sportGauge: "#e94560"
    readonly property color sportNeedle: "#ff6b6b"
    readonly property color sportText: "#ffffff"
    readonly property color sportAccent: "#ff4757"

    // Eco 模式颜色
    readonly property color ecoBg: "#0a1a0a"
    readonly property color ecoGauge: "#00b894"
    readonly property color ecoNeedle: "#55efc4"
    readonly property color ecoText: "#dfe6e9"
    readonly property color ecoAccent: "#00cec9"

    // 当前主题颜色(根据isSportMode切换)
    readonly property color backgroundColor: isSportMode ? sportBg : ecoBg
    readonly property color gaugeColor: isSportMode ? sportGauge : ecoGauge
    readonly property color needleColor: isSportMode ? sportNeedle : ecoNeedle
    readonly property color textColor: isSportMode ? sportText : ecoText
    readonly property color accentColor: isSportMode ? sportAccent : ecoAccent
}
