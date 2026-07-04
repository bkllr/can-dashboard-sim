#include "obdmanager.h"
#include "logging.h"

#include <linux/can.h>
#include <linux/can/raw.h>
#include <sys/socket.h>
#include <sys/ioctl.h>
#include <sys/select.h>
#include <net/if.h>
#include <unistd.h>
#include <cstring>
#include <cerrno>

OBDManager::OBDManager(const QString &interface, QObject *parent)
    : QObject(parent), m_interface(interface)
{
    m_responseTimer = new QTimer(this);
    m_responseTimer->setInterval(200); // Poll every 200ms
    connect(m_responseTimer, &QTimer::timeout, this, &OBDManager::checkResponses);
}

OBDManager::~OBDManager()
{
    stop();
}

bool OBDManager::start()
{
    // Create CAN socket
    m_socketFd = ::socket(PF_CAN, SOCK_RAW, CAN_RAW);
    if (m_socketFd < 0) {
        emit obdError(QString("Failed to create OBD socket: %1").arg(strerror(errno)));
        return false;
    }

    // Get interface index
    struct ifreq ifr;
    std::memset(&ifr, 0, sizeof(ifr));
    std::strncpy(ifr.ifr_name, m_interface.toLocal8Bit().constData(), IFNAMSIZ - 1);
    if (::ioctl(m_socketFd, SIOCGIFINDEX, &ifr) < 0) {
        emit obdError(QString("Failed to get interface index for %1: %2")
                       .arg(m_interface, strerror(errno)));
        ::close(m_socketFd);
        m_socketFd = -1;
        return false;
    }

    // Set CAN filter: only accept OBD response (0x7E8)
    struct can_filter filter;
    filter.can_id   = OBD_RESPONSE_ID;
    filter.can_mask = CAN_SFF_MASK;
    if (::setsockopt(m_socketFd, SOL_CAN_RAW, CAN_RAW_FILTER, &filter, sizeof(filter)) < 0) {
        emit obdError(QString("Failed to set OBD CAN filter: %1").arg(strerror(errno)));
        ::close(m_socketFd);
        m_socketFd = -1;
        return false;
    }

    // Bind socket to interface
    struct sockaddr_can addr;
    std::memset(&addr, 0, sizeof(addr));
    addr.can_family = AF_CAN;
    addr.can_ifindex = ifr.ifr_ifindex;
    if (::bind(m_socketFd, reinterpret_cast<struct sockaddr *>(&addr), sizeof(addr)) < 0) {
        emit obdError(QString("Failed to bind OBD socket: %1").arg(strerror(errno)));
        ::close(m_socketFd);
        m_socketFd = -1;
        return false;
    }

    m_responseTimer->start();
    LOG_INFO("OBDManager", QString("Started on interface %1").arg(m_interface));
    return true;
}

void OBDManager::stop()
{
    m_responseTimer->stop();
    if (m_socketFd >= 0) {
        ::close(m_socketFd);
        m_socketFd = -1;
    }
}

bool OBDManager::sendFrame(quint32 canId, const QByteArray &data)
{
    if (m_socketFd < 0) {
        emit obdError("OBD socket not open");
        return false;
    }

    struct can_frame frame;
    std::memset(&frame, 0, sizeof(frame));
    frame.can_id = canId;
    frame.can_dlc = static_cast<quint8>(qMin(data.size(), 8));
    std::memcpy(frame.data, data.constData(), frame.can_dlc);

    ssize_t nbytes = ::write(m_socketFd, &frame, sizeof(frame));
    if (nbytes < 0) {
        emit obdError(QString("OBD frame write failed: %1").arg(strerror(errno)));
        return false;
    }
    return true;
}

void OBDManager::requestDTC()
{
    // OBD-II Mode 03: Read stored DTCs
    // ISO 15765-4 header: [numBytes, mode]
    QByteArray data;
    data.append(static_cast<char>(0x02));  // Number of bytes (excluding this one)
    data.append(static_cast<char>(0x03));  // Mode 03: Read DTCs
    data.append(static_cast<char>(0x00));  // Padding
    data.append(static_cast<char>(0x00));
    data.append(static_cast<char>(0x00));
    data.append(static_cast<char>(0x00));
    data.append(static_cast<char>(0x00));
    data.append(static_cast<char>(0x00));

    if (sendFrame(OBD_REQUEST_ID, data)) {
        m_waitingForResponse = true;
        LOG_INFO("OBDManager", "Sent Mode 03 (Read DTC) request");
    }
}

void OBDManager::requestCoolantTemp()
{
    // OBD-II Mode 01 PID 05: Coolant Temperature
    QByteArray data;
    data.append(static_cast<char>(0x02));  // 2 bytes
    data.append(static_cast<char>(0x01));  // Mode 01: Current data
    data.append(static_cast<char>(0x05));  // PID 05: Coolant temp
    data.append(static_cast<char>(0x00));
    data.append(static_cast<char>(0x00));
    data.append(static_cast<char>(0x00));
    data.append(static_cast<char>(0x00));
    data.append(static_cast<char>(0x00));

    if (sendFrame(OBD_REQUEST_ID, data)) {
        m_waitingForResponse = true;
        LOG_INFO("OBDManager", "Sent Mode 01 PID 05 (Coolant Temp) request");
    }
}

void OBDManager::requestEngineRPM()
{
    // OBD-II Mode 01 PID 0C: Engine RPM
    QByteArray data;
    data.append(static_cast<char>(0x02));  // 2 bytes
    data.append(static_cast<char>(0x01));  // Mode 01: Current data
    data.append(static_cast<char>(0x0C));  // PID 0C: Engine RPM
    data.append(static_cast<char>(0x00));
    data.append(static_cast<char>(0x00));
    data.append(static_cast<char>(0x00));
    data.append(static_cast<char>(0x00));
    data.append(static_cast<char>(0x00));

    if (sendFrame(OBD_REQUEST_ID, data)) {
        m_waitingForResponse = true;
        LOG_INFO("OBDManager", "Sent Mode 01 PID 0C (Engine RPM) request");
    }
}

void OBDManager::checkResponses()
{
    if (m_socketFd < 0) return;

    fd_set readSet;
    FD_ZERO(&readSet);
    FD_SET(m_socketFd, &readSet);

    struct timeval tv;
    tv.tv_sec = 0;
    tv.tv_usec = 0; // Non-blocking

    int ret = ::select(m_socketFd + 1, &readSet, nullptr, nullptr, &tv);
    if (ret <= 0) {
        // No data available; if we were waiting, check timeout
        // (timeout handled externally or via simple flag)
        return;
    }

    struct can_frame frame;
    ssize_t nbytes = ::read(m_socketFd, &frame, sizeof(frame));
    if (nbytes < static_cast<ssize_t>(sizeof(struct can_frame))) return;

    quint32 canId = frame.can_id & CAN_SFF_MASK;
    if (canId != OBD_RESPONSE_ID) return;

    m_waitingForResponse = false;

    // Parse OBD-II response
    if (frame.can_dlc < 2) return;

    quint8 responseMode = static_cast<quint8>(frame.data[0]);
    QByteArray respData(reinterpret_cast<const char *>(frame.data), frame.can_dlc);

    // Build hex string for display
    QString hexStr;
    for (int i = 0; i < frame.can_dlc; ++i) {
        hexStr += QString("%1 ").arg(static_cast<quint8>(frame.data[i]), 2, 16, QChar('0')).toUpper();
    }
    hexStr = hexStr.trimmed();

    emit responseReceived(responseMode, hexStr);

    if (responseMode == 0x43) {
        // Response to Mode 03 (Read DTC)
        int dtcCount = static_cast<quint8>(frame.data[1]);
        QStringList codes = decodeDTCs(respData, dtcCount);
        emit dtcReceived(codes, dtcCount);
        LOG_INFO("OBDManager", QString("Received %1 DTC(s): %2")
                 .arg(dtcCount).arg(codes.join(", ")));
    } else if (responseMode == 0x41) {
        // Response to Mode 01 (Current Data)
        if (frame.can_dlc >= 3) {
            quint8 pid = static_cast<quint8>(frame.data[2]);
            if (pid == 0x05 && frame.can_dlc >= 4) {
                // Coolant temp: A - 40
                int rawTemp = static_cast<quint8>(frame.data[3]) - 40;
                LOG_INFO("OBDManager", QString("OBD-II Coolant Temp: %1 °C").arg(rawTemp));
            } else if (pid == 0x0C && frame.can_dlc >= 5) {
                // Engine RPM: ((A*256)+B)/4
                int rawRpm = (static_cast<quint8>(frame.data[3]) * 256 +
                              static_cast<quint8>(frame.data[4])) / 4;
                LOG_INFO("OBDManager", QString("OBD-II Engine RPM: %1").arg(rawRpm));
            }
        }
    }
}

QStringList OBDManager::decodeDTCs(const QByteArray &data, int dtcCount)
{
    QStringList codes;
    // DTC data starts at byte 2 (after response mode and count)
    // Each DTC is 2 bytes
    int offset = 2;
    for (int i = 0; i < dtcCount && (offset + 1) < data.size(); ++i) {
        quint8 high = static_cast<quint8>(data[offset]);
        quint8 low  = static_cast<quint8>(data[offset + 1]);
        if (high != 0x00 || low != 0x00) {
            codes.append(decodeDTCCode(high, low));
        }
        offset += 2;
    }
    return codes;
}

QString OBDManager::decodeDTCCode(quint8 high, quint8 low)
{
    // DTC format: first nibble determines category
    // 0 = P (Powertrain), 1 = C (Chassis), 2 = B (Body), 3 = U (Network)
    static const char categories[] = {'P', 'C', 'B', 'U'};
    char cat = categories[(high >> 6) & 0x03];

    // Second nibble: digit 2
    int d2 = (high >> 4) & 0x03;
    // Third nibble: digit 3
    int d3 = high & 0x0F;
    // Fourth nibble: digit 4
    int d4 = (low >> 4) & 0x0F;
    // Fifth nibble: digit 5
    int d5 = low & 0x0F;

    return QString("%1%2%3%4%5").arg(cat).arg(d2).arg(d3).arg(d4).arg(d5);
}
