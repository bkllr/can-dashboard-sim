#include "canreader.h"
#include "logging.h"

#include <linux/can.h>
#include <linux/can/raw.h>
#include <sys/socket.h>
#include <sys/ioctl.h>
#include <net/if.h>
#include <sys/select.h>
#include <unistd.h>
#include <cstring>

CANReader::CANReader(const QString &interface, QObject *parent)
    : QObject(parent), m_interface(interface)
{
}

CANReader::~CANReader()
{
    stop();
    if (m_socketFd >= 0) {
        ::close(m_socketFd);
        m_socketFd = -1;
    }
}

void CANReader::start()
{
    // Create PF_CAN socket
    m_socketFd = ::socket(PF_CAN, SOCK_RAW, CAN_RAW);
    if (m_socketFd < 0) {
        emit errorOccurred(QString("Failed to create CAN socket: %1").arg(strerror(errno)));
        return;
    }

    // Get interface index
    struct ifreq ifr;
    std::memset(&ifr, 0, sizeof(ifr));
    std::strncpy(ifr.ifr_name, m_interface.toLocal8Bit().constData(), IFNAMSIZ - 1);
    if (::ioctl(m_socketFd, SIOCGIFINDEX, &ifr) < 0) {
        emit errorOccurred(QString("Failed to get interface index for %1: %2")
                           .arg(m_interface, strerror(errno)));
        ::close(m_socketFd);
        m_socketFd = -1;
        return;
    }

    // Set CAN filters: accept only 0x100, 0x200, 0x7E8
    struct can_filter filters[3];
    filters[0].can_id   = 0x100;
    filters[0].can_mask = CAN_SFF_MASK;
    filters[1].can_id   = 0x200;
    filters[1].can_mask = CAN_SFF_MASK;
    filters[2].can_id   = 0x7E8;
    filters[2].can_mask = CAN_SFF_MASK;
    if (::setsockopt(m_socketFd, SOL_CAN_RAW, CAN_RAW_FILTER, &filters, sizeof(filters)) < 0) {
        emit errorOccurred(QString("Failed to set CAN filters: %1").arg(strerror(errno)));
        ::close(m_socketFd);
        m_socketFd = -1;
        return;
    }

    // Bind socket to CAN interface
    struct sockaddr_can addr;
    std::memset(&addr, 0, sizeof(addr));
    addr.can_family = AF_CAN;
    addr.can_ifindex = ifr.ifr_ifindex;
    if (::bind(m_socketFd, reinterpret_cast<struct sockaddr *>(&addr), sizeof(addr)) < 0) {
        emit errorOccurred(QString("Failed to bind CAN socket: %1").arg(strerror(errno)));
        ::close(m_socketFd);
        m_socketFd = -1;
        return;
    }

    LOG_INFO("CANReader", QString("Started on interface %1").arg(m_interface));
    m_running = true;
    m_noDataCounter = 0;

    // Blocking read loop with select()
    while (m_running) {
        fd_set readSet;
        FD_ZERO(&readSet);
        FD_SET(m_socketFd, &readSet);

        struct timeval timeout;
        timeout.tv_sec = RECV_TIMEOUT_MS / 1000;
        timeout.tv_usec = (RECV_TIMEOUT_MS % 1000) * 1000;

        int ret = ::select(m_socketFd + 1, &readSet, nullptr, nullptr, &timeout);
        if (ret < 0) {
            if (errno == EINTR) continue;
            emit errorOccurred(QString("select() failed: %1").arg(strerror(errno)));
            break;
        } else if (ret == 0) {
            // Timeout
            m_noDataCounter++;
            if (m_noDataCounter >= MAX_NO_DATA_COUNT) {
                LOG_WARN("CANReader", "Connection lost: no data received");
                emit connectionLost();
                m_noDataCounter = 0;
            }
            continue;
        }

        // Data available
        struct can_frame frame;
        ssize_t nbytes = ::read(m_socketFd, &frame, sizeof(frame));
        if (nbytes < 0) {
            if (errno == EINTR) continue;
            emit errorOccurred(QString("read() failed: %1").arg(strerror(errno)));
            break;
        }
        if (nbytes < static_cast<ssize_t>(sizeof(struct can_frame))) {
            continue;
        }

        m_noDataCounter = 0;
        QByteArray data(reinterpret_cast<const char *>(frame.data), frame.can_dlc);
        emit frameReceived(frame.can_id & CAN_SFF_MASK, data, frame.can_dlc);
    }

    LOG_INFO("CANReader", "Read loop exited");
}

void CANReader::stop()
{
    m_running = false;
}
