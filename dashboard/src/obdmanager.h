#pragma once
#include <QObject>
#include <QTimer>
#include <QStringList>
#include <atomic>

/**
 * @brief OBD-II Diagnostic Manager
 *
 * Manages OBD-II diagnostic communication over CAN bus.
 * Sends diagnostic requests (Mode 03 - Read DTC) and parses responses.
 */
class OBDManager : public QObject {
    Q_OBJECT
public:
    explicit OBDManager(const QString &interface = "vcan0", QObject *parent = nullptr);
    ~OBDManager();

    bool start();
    void stop();

public slots:
    /**
     * @brief Send OBD-II Mode 03 (Read DTC) request
     * Sends a request to CAN ID 0x7DF asking for stored DTCs.
     */
    void requestDTC();

    /**
     * @brief Send OBD-II Mode 01 PID 05 (Read Coolant Temp) request
     */
    void requestCoolantTemp();

    /**
     * @brief Send OBD-II Mode 01 PID 0C (Read Engine RPM) request
     */
    void requestEngineRPM();

signals:
    /**
     * @brief Emitted when DTC codes are successfully decoded from response
     * @param codes List of DTC code strings (e.g. "P0100", "P0301")
     * @param count Number of DTCs reported
     */
    void dtcReceived(const QStringList &codes, int count);

    /**
     * @brief Emitted when a generic OBD-II response is received
     * @param mode The response mode (request mode + 0x40)
     * @param data Raw response data bytes as hex string
     */
    void responseReceived(int mode, const QString &data);

    /**
     * @brief Emitted when no response is received within timeout
     */
    void diagnosticTimeout();

    /**
     * @brief Emitted on socket or communication error
     * @param errorMsg Error description
     */
    void obdError(const QString &errorMsg);

private slots:
    void checkResponses();

private:
    bool sendFrame(quint32 canId, const QByteArray &data);
    QStringList decodeDTCs(const QByteArray &data, int dtcCount);
    QString decodeDTCCode(quint8 high, quint8 low);

    int m_socketFd = -1;
    QString m_interface;
    QTimer *m_responseTimer = nullptr;
    bool m_waitingForResponse = false;
    static constexpr int RESPONSE_TIMEOUT_MS = 3000;
    static constexpr quint32 OBD_REQUEST_ID = 0x7DF;
    static constexpr quint32 OBD_RESPONSE_ID = 0x7E8;
};
