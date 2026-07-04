#pragma once
#include <QObject>
#include <QTimer>
#include <QVariantList>
#include <QVector>
#include <QStringList>

class VehicleDataModel : public QObject {
    Q_OBJECT

    // Engine data
    Q_PROPERTY(double speed READ speed NOTIFY speedChanged)
    Q_PROPERTY(double rpm READ rpm NOTIFY rpmChanged)
    Q_PROPERTY(double coolantTemp READ coolantTemp NOTIFY coolantTempChanged)
    Q_PROPERTY(double fuelLevel READ fuelLevel NOTIFY fuelLevelChanged)

    // Body signals
    Q_PROPERTY(bool leftTurnSignal READ leftTurnSignal NOTIFY leftTurnSignalChanged)
    Q_PROPERTY(bool rightTurnSignal READ rightTurnSignal NOTIFY rightTurnSignalChanged)
    Q_PROPERTY(bool highBeam READ highBeam NOTIFY highBeamChanged)
    Q_PROPERTY(bool lowBeam READ lowBeam NOTIFY lowBeamChanged)
    Q_PROPERTY(bool absFault READ absFault NOTIFY absFaultChanged)
    Q_PROPERTY(bool seatBeltWarning READ seatBeltWarning NOTIFY seatBeltWarningChanged)
    Q_PROPERTY(bool parkingBrake READ parkingBrake NOTIFY parkingBrakeChanged)
    Q_PROPERTY(bool doorOpen READ doorOpen NOTIFY doorOpenChanged)

    // System state
    Q_PROPERTY(bool canConnected READ canConnected NOTIFY canConnectedChanged)
    Q_PROPERTY(QString lastError READ lastError NOTIFY lastErrorChanged)

    // Statistics
    Q_PROPERTY(int frameCount READ frameCount NOTIFY frameCountChanged)
    Q_PROPERTY(double frameRate READ frameRate NOTIFY frameRateChanged)
    Q_PROPERTY(int errorCount READ errorCount NOTIFY errorCountChanged)
    Q_PROPERTY(double busLoad READ busLoad NOTIFY busLoadChanged)

    // Log entries
    Q_PROPERTY(QVariantList logEntries READ logEntries NOTIFY logEntriesChanged)

    // OBD-II Diagnostics
    Q_PROPERTY(QStringList dtcCodes READ dtcCodes NOTIFY dtcCodesChanged)
    Q_PROPERTY(int dtcCount READ dtcCount NOTIFY dtcCountChanged)
    Q_PROPERTY(QString lastObdResponse READ lastObdResponse NOTIFY lastObdResponseChanged)
    Q_PROPERTY(bool diagnosticActive READ diagnosticActive NOTIFY diagnosticActiveChanged)

public:
    explicit VehicleDataModel(QObject *parent = nullptr);

    // Getters
    double speed() const { return m_speed; }
    double rpm() const { return m_rpm; }
    double coolantTemp() const { return m_coolantTemp; }
    double fuelLevel() const { return m_fuelLevel; }
    bool leftTurnSignal() const { return m_leftTurnSignal; }
    bool rightTurnSignal() const { return m_rightTurnSignal; }
    bool highBeam() const { return m_highBeam; }
    bool lowBeam() const { return m_lowBeam; }
    bool absFault() const { return m_absFault; }
    bool seatBeltWarning() const { return m_seatBeltWarning; }
    bool parkingBrake() const { return m_parkingBrake; }
    bool doorOpen() const { return m_doorOpen; }
    bool canConnected() const { return m_canConnected; }
    QString lastError() const { return m_lastError; }
    int frameCount() const { return m_frameCount; }
    double frameRate() const { return m_frameRate; }
    int errorCount() const { return m_errorCount; }
    double busLoad() const { return m_busLoad; }
    QVariantList logEntries() const { return m_logEntries; }
    QStringList dtcCodes() const { return m_dtcCodes; }
    int dtcCount() const { return m_dtcCount; }
    QString lastObdResponse() const { return m_lastObdResponse; }
    bool diagnosticActive() const { return m_diagnosticActive; }

    // Setters (emit signal only on value change)
    void setSpeed(double v);
    void setRpm(double v);
    void setCoolantTemp(double v);
    void setFuelLevel(double v);
    void setLeftTurnSignal(bool v);
    void setRightTurnSignal(bool v);
    void setHighBeam(bool v);
    void setLowBeam(bool v);
    void setAbsFault(bool v);
    void setSeatBeltWarning(bool v);
    void setParkingBrake(bool v);
    void setDoorOpen(bool v);
    void setCanConnected(bool v);
    void setLastError(const QString &v);

    // Statistics
    void incrementFrameCount();
    void incrementErrorCount();

    // OBD-II
    void setDtcCodes(const QStringList &codes, int count);
    void setLastObdResponse(const QString &response);
    void setDiagnosticActive(bool active);
    Q_INVOKABLE void clearDtcCodes();

    // Signal trend data for QML SignalChart
    Q_INVOKABLE QVariantList getSpeedHistory() const;
    Q_INVOKABLE QVariantList getRpmHistory() const;

    // Data log
    Q_INVOKABLE void addLogEntry(const QString &entry);

signals:
    void speedChanged();
    void rpmChanged();
    void coolantTempChanged();
    void fuelLevelChanged();
    void leftTurnSignalChanged();
    void rightTurnSignalChanged();
    void highBeamChanged();
    void lowBeamChanged();
    void absFaultChanged();
    void seatBeltWarningChanged();
    void parkingBrakeChanged();
    void doorOpenChanged();
    void canConnectedChanged();
    void lastErrorChanged();
    void frameCountChanged();
    void frameRateChanged();
    void errorCountChanged();
    void busLoadChanged();
    void logEntriesChanged();
    void dtcCodesChanged();
    void dtcCountChanged();
    void lastObdResponseChanged();
    void diagnosticActiveChanged();

private slots:
    void updateStats();
    void recordHistory();

private:
    double m_speed = 0.0;
    double m_rpm = 0.0;
    double m_coolantTemp = 0.0;
    double m_fuelLevel = 0.0;
    bool m_leftTurnSignal = false;
    bool m_rightTurnSignal = false;
    bool m_highBeam = false;
    bool m_lowBeam = false;
    bool m_absFault = false;
    bool m_seatBeltWarning = false;
    bool m_parkingBrake = false;
    bool m_doorOpen = false;
    bool m_canConnected = false;
    QString m_lastError;

    // Statistics
    int m_frameCount = 0;
    double m_frameRate = 0.0;
    int m_errorCount = 0;
    double m_busLoad = 0.0;
    int m_framesInLastSecond = 0;
    QTimer *m_statsTimer = nullptr;

    // Signal history (last 100 points, 100ms sampling)
    QVector<double> m_speedHistory;
    QVector<double> m_rpmHistory;
    static constexpr int MAX_HISTORY_POINTS = 100;
    QTimer *m_historyTimer = nullptr;

    // Log entries
    QVariantList m_logEntries;
    static constexpr int MAX_LOG_ENTRIES = 50;

    // OBD-II Diagnostics
    QStringList m_dtcCodes;
    int m_dtcCount = 0;
    QString m_lastObdResponse;
    bool m_diagnosticActive = false;
};
