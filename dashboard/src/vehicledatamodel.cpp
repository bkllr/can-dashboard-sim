#include "vehicledatamodel.h"
#include "logging.h"

#include <QDateTime>
#include <QtMath>

VehicleDataModel::VehicleDataModel(QObject *parent)
    : QObject(parent)
{
    // Statistics timer - fires every 1 second
    m_statsTimer = new QTimer(this);
    m_statsTimer->setInterval(1000);
    connect(m_statsTimer, &QTimer::timeout, this, &VehicleDataModel::updateStats);
    m_statsTimer->start();

    // History timer - fires every 100ms to record speed/rpm history
    m_historyTimer = new QTimer(this);
    m_historyTimer->setInterval(100);
    connect(m_historyTimer, &QTimer::timeout, this, &VehicleDataModel::recordHistory);
    m_historyTimer->start();

    LOG_INFO("VehicleDataModel", "Initialized");
}

// === Setters (only emit on value change) ===

void VehicleDataModel::setSpeed(double v)
{
    if (!qFuzzyCompare(m_speed, v)) {
        m_speed = v;
        emit speedChanged();
    }
}

void VehicleDataModel::setRpm(double v)
{
    if (!qFuzzyCompare(m_rpm, v)) {
        m_rpm = v;
        emit rpmChanged();
    }
}

void VehicleDataModel::setCoolantTemp(double v)
{
    if (!qFuzzyCompare(m_coolantTemp, v)) {
        m_coolantTemp = v;
        emit coolantTempChanged();
    }
}

void VehicleDataModel::setFuelLevel(double v)
{
    if (!qFuzzyCompare(m_fuelLevel, v)) {
        m_fuelLevel = v;
        emit fuelLevelChanged();
    }
}

void VehicleDataModel::setLeftTurnSignal(bool v)
{
    if (m_leftTurnSignal != v) {
        m_leftTurnSignal = v;
        emit leftTurnSignalChanged();
    }
}

void VehicleDataModel::setRightTurnSignal(bool v)
{
    if (m_rightTurnSignal != v) {
        m_rightTurnSignal = v;
        emit rightTurnSignalChanged();
    }
}

void VehicleDataModel::setHighBeam(bool v)
{
    if (m_highBeam != v) {
        m_highBeam = v;
        emit highBeamChanged();
    }
}

void VehicleDataModel::setLowBeam(bool v)
{
    if (m_lowBeam != v) {
        m_lowBeam = v;
        emit lowBeamChanged();
    }
}

void VehicleDataModel::setAbsFault(bool v)
{
    if (m_absFault != v) {
        m_absFault = v;
        emit absFaultChanged();
    }
}

void VehicleDataModel::setSeatBeltWarning(bool v)
{
    if (m_seatBeltWarning != v) {
        m_seatBeltWarning = v;
        emit seatBeltWarningChanged();
    }
}

void VehicleDataModel::setParkingBrake(bool v)
{
    if (m_parkingBrake != v) {
        m_parkingBrake = v;
        emit parkingBrakeChanged();
    }
}

void VehicleDataModel::setDoorOpen(bool v)
{
    if (m_doorOpen != v) {
        m_doorOpen = v;
        emit doorOpenChanged();
    }
}

void VehicleDataModel::setCanConnected(bool v)
{
    if (m_canConnected != v) {
        m_canConnected = v;
        emit canConnectedChanged();
    }
}

void VehicleDataModel::setLastError(const QString &v)
{
    if (m_lastError != v) {
        m_lastError = v;
        emit lastErrorChanged();
        incrementErrorCount();
        addLogEntry(QString("[ERROR] %1").arg(v));
    }
}

// === Statistics ===

void VehicleDataModel::incrementFrameCount()
{
    m_frameCount++;
    m_framesInLastSecond++;
    emit frameCountChanged();
}

void VehicleDataModel::incrementErrorCount()
{
    m_errorCount++;
    emit errorCountChanged();
}

void VehicleDataModel::updateStats()
{
    // Calculate frame rate (frames per second)
    double newFrameRate = static_cast<double>(m_framesInLastSecond);
    if (!qFuzzyCompare(m_frameRate, newFrameRate)) {
        m_frameRate = newFrameRate;
        emit frameRateChanged();
    }

    // Estimate bus load: frames/s * 8bytes * 8bits / nominal_bitrate * 100%
    // Assuming 500kbps CAN bus, standard frame overhead ~47 bits + 8*8=64 data bits = 111 bits per frame
    double newBusLoad = (m_framesInLastSecond * 111.0) / 500000.0 * 100.0;
    if (!qFuzzyCompare(m_busLoad, newBusLoad)) {
        m_busLoad = newBusLoad;
        emit busLoadChanged();
    }

    m_framesInLastSecond = 0;
}

void VehicleDataModel::recordHistory()
{
    // Record current speed
    m_speedHistory.append(m_speed);
    if (m_speedHistory.size() > MAX_HISTORY_POINTS) {
        m_speedHistory.removeFirst();
    }

    // Record current RPM
    m_rpmHistory.append(m_rpm);
    if (m_rpmHistory.size() > MAX_HISTORY_POINTS) {
        m_rpmHistory.removeFirst();
    }
}

// === History accessors for QML ===

QVariantList VehicleDataModel::getSpeedHistory() const
{
    QVariantList list;
    list.reserve(m_speedHistory.size());
    for (double val : m_speedHistory) {
        list.append(val);
    }
    return list;
}

QVariantList VehicleDataModel::getRpmHistory() const
{
    QVariantList list;
    list.reserve(m_rpmHistory.size());
    for (double val : m_rpmHistory) {
        list.append(val);
    }
    return list;
}

// === Data log ===

void VehicleDataModel::addLogEntry(const QString &entry)
{
    QString timestampedEntry = QString("[%1] %2")
        .arg(QDateTime::currentDateTime().toString("hh:mm:ss.zzz"), entry);

    m_logEntries.prepend(timestampedEntry);

    // Keep log size bounded
    while (m_logEntries.size() > MAX_LOG_ENTRIES) {
        m_logEntries.removeLast();
    }

    emit logEntriesChanged();
}

// === OBD-II Diagnostics ===

void VehicleDataModel::setDtcCodes(const QStringList &codes, int count)
{
    m_dtcCodes = codes;
    m_dtcCount = count;
    emit dtcCodesChanged();
    emit dtcCountChanged();

    if (count > 0) {
        addLogEntry(QString("[OBD-II] Found %1 DTC(s): %2").arg(count).arg(codes.join(", ")));
    } else {
        addLogEntry("[OBD-II] No DTCs stored");
    }
}

void VehicleDataModel::setLastObdResponse(const QString &response)
{
    if (m_lastObdResponse != response) {
        m_lastObdResponse = response;
        emit lastObdResponseChanged();
    }
}

void VehicleDataModel::setDiagnosticActive(bool active)
{
    if (m_diagnosticActive != active) {
        m_diagnosticActive = active;
        emit diagnosticActiveChanged();
    }
}

void VehicleDataModel::clearDtcCodes()
{
    m_dtcCodes.clear();
    m_dtcCount = 0;
    m_lastObdResponse.clear();
    m_diagnosticActive = false;
    emit dtcCodesChanged();
    emit dtcCountChanged();
    emit lastObdResponseChanged();
    emit diagnosticActiveChanged();
    addLogEntry("[OBD-II] Diagnostic data cleared");
}
