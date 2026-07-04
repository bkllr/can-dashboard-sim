find_package(Qt6 REQUIRED COMPONENTS Core Quick QuickControls2)

# qt_standard_project_setup() requires Qt 6.3+; manually set for Qt 6.2
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_AUTOUIC ON)

qt_add_executable(dashboard
    src/main.cpp
    src/canreader.h
    src/canreader.cpp
    src/dbcparser.h
    src/dbcparser.cpp
    src/candataparser.h
    src/candataparser.cpp
    src/vehicledatamodel.h
    src/vehicledatamodel.cpp
    src/obdmanager.h
    src/obdmanager.cpp
    src/logging.h
)

qt_add_qml_module(dashboard
    URI Dashboard
    VERSION 1.0
    QML_FILES
        qml/Dashboard.qml
        qml/SpeedGauge.qml
        qml/RpmGauge.qml
        qml/GaugeBase.qml
        qml/IndicatorBar.qml
        qml/InfoPanel.qml
        qml/DataLogger.qml
        qml/ThemeManager.qml
        qml/SignalChart.qml
        qml/StatsPanel.qml
        qml/DiagnosticPanel.qml
    RESOURCES
        dbc/vehicle.dbc
)

target_link_libraries(dashboard PRIVATE
    Qt6::Core
    Qt6::Quick
    Qt6::QuickControls2
)
