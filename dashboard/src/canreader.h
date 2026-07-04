#pragma once
#include <QObject>
#include <QByteArray>
#include <atomic>

class CANReader : public QObject {
    Q_OBJECT
public:
    explicit CANReader(const QString &interface = "vcan0", QObject *parent = nullptr);
    ~CANReader();

public slots:
    void start();   // Called in worker thread, enters blocking read loop
    void stop();    // Sets the stop flag

signals:
    void frameReceived(quint32 canId, QByteArray data, quint8 dlc);
    void errorOccurred(const QString &errorMsg);
    void connectionLost();

private:
    int m_socketFd = -1;
    std::atomic<bool> m_running{false};
    QString m_interface;
    static constexpr int RECV_TIMEOUT_MS = 1000;
    int m_noDataCounter = 0;
    static constexpr int MAX_NO_DATA_COUNT = 3;
};
