#include "candataparser.h"
#include "vehicledatamodel.h"
#include "logging.h"

#include <QTextStream>
#include <QDateTime>
#include <QtMath>
#include <algorithm>

CANDataParser::CANDataParser(VehicleDataModel *model, QObject *parent)
    : QObject(parent), m_model(model)
{
}

bool CANDataParser::loadDBC(const QString &filePath)
{
    bool result = m_dbcParser.parse(filePath);
    if (result) {
        LOG_INFO("CANDataParser", QString("DBC loaded with %1 messages")
                 .arg(m_dbcParser.messages().size()));
    } else {
        LOG_ERROR("CANDataParser", QString("Failed to load DBC: %1").arg(filePath));
    }
    return result;
}

void CANDataParser::setRecordFile(const QString &path)
{
    if (m_recordFile) {
        m_recordFile->close();
        delete m_recordFile;
        m_recordFile = nullptr;
    }

    if (path.isEmpty()) {
        m_recording = false;
        return;
    }

    m_recordFile = new QFile(path, this);
    if (!m_recordFile->open(QIODevice::WriteOnly | QIODevice::Text)) {
        LOG_ERROR("CANDataParser", QString("Failed to open record file: %1").arg(path));
        delete m_recordFile;
        m_recordFile = nullptr;
        m_recording = false;
        return;
    }

    // Write ASC header
    QTextStream out(m_recordFile);
    out << "date " << QDateTime::currentDateTime().toString("ddd MMM dd hh:mm:ss.zzz ap yyyy") << "\n";
    out << "base hex  timestamps absolute\n";
    out << "internal events logged\n";

    m_recordTimer.start();
    m_recording = true;
    LOG_INFO("CANDataParser", QString("Recording to: %1").arg(path));
}

void CANDataParser::parseFrame(quint32 canId, QByteArray data, quint8 dlc)
{
    Q_UNUSED(dlc);

    // Record ASC if enabled
    if (m_recording && m_recordFile) {
        double elapsed = m_recordTimer.elapsed() / 1000.0;
        QTextStream out(m_recordFile);
        out << QString::number(elapsed, 'f', 6) << " 1 "
            << QString::number(canId, 16).toUpper() << "h Rx d " << data.size();
        for (int i = 0; i < data.size(); ++i) {
            out << " " << QString("%1").arg(static_cast<quint8>(data[i]), 2, 16, QChar('0')).toUpper();
        }
        out << "\n";
        m_recordFile->flush();
    }

    // Look up message definition in DBC
    const auto &messages = m_dbcParser.messages();
    if (!messages.contains(canId)) {
        return;
    }

    const DBCMessage &msg = messages[canId];
    QMap<QString, double> values;

    // Decode all signals in this message
    for (const DBCSignal &signal : msg.signalList) {
        double value = extractSignalValue(data, signal);
        values.insert(signal.name, value);
    }

    // Update frame statistics
    m_model->incrementFrameCount();

    // Apply decoded values to the model
    if (canId == 0x100) {  // EngineStatus
        applyEngineStatus(values);
    } else if (canId == 0x200) {  // BodyStatus
        applyBodyStatus(values);
    }

    // Mark CAN as connected
    m_model->setCanConnected(true);
}

double CANDataParser::extractSignalValue(const QByteArray &data, const DBCSignal &signal)
{
    if (data.size() < 1) return 0.0;

    uint64_t rawValue = 0;

    if (signal.isLittleEndian) {
        // Intel byte order (little-endian)
        int startByte = signal.startBit / 8;
        int bitOffset = signal.startBit % 8;

        // Build a 64-bit value from the relevant bytes (little-endian)
        uint64_t fullValue = 0;
        int bytesNeeded = (bitOffset + signal.length + 7) / 8;
        for (int i = 0; i < bytesNeeded && (startByte + i) < data.size(); ++i) {
            fullValue |= static_cast<uint64_t>(static_cast<quint8>(data[startByte + i])) << (i * 8);
        }

        // Shift right by bit offset and mask
        rawValue = (fullValue >> bitOffset) & ((1ULL << signal.length) - 1);
    } else {
        // Motorola byte order (big-endian)
        // Convert Motorola start bit to actual bit position
        int startByte = signal.startBit / 8;
        int startBitInByte = signal.startBit % 8;

        int bitsRead = 0;
        int currentByte = startByte;
        int currentBit = startBitInByte;

        while (bitsRead < signal.length && currentByte < data.size()) {
            int bitsInThisByte = currentBit + 1;
            int bitsToRead = std::min(bitsInThisByte, signal.length - bitsRead);

            uint8_t byteVal = static_cast<quint8>(data[currentByte]);
            uint8_t mask = ((1 << bitsToRead) - 1) << (currentBit - bitsToRead + 1);
            uint8_t extracted = (byteVal & mask) >> (currentBit - bitsToRead + 1);

            rawValue = (rawValue << bitsToRead) | extracted;
            bitsRead += bitsToRead;

            currentByte++;
            currentBit = 7;
        }
    }

    // Sign extension for signed signals
    double physicalValue;
    if (signal.isSigned && (rawValue & (1ULL << (signal.length - 1)))) {
        int64_t signedRaw = static_cast<int64_t>(rawValue) - (1LL << signal.length);
        physicalValue = signedRaw * signal.factor + signal.offset;
    } else {
        physicalValue = static_cast<double>(rawValue) * signal.factor + signal.offset;
    }

    // Clamp to defined range
    physicalValue = std::clamp(physicalValue, signal.minimum, signal.maximum);

    return physicalValue;
}

void CANDataParser::applyEngineStatus(const QMap<QString, double> &values)
{
    if (values.contains("VehicleSpeed"))
        m_model->setSpeed(values["VehicleSpeed"]);
    if (values.contains("EngineRPM"))
        m_model->setRpm(values["EngineRPM"]);
    if (values.contains("CoolantTemp"))
        m_model->setCoolantTemp(values["CoolantTemp"]);
    if (values.contains("FuelLevel"))
        m_model->setFuelLevel(values["FuelLevel"]);
}

void CANDataParser::applyBodyStatus(const QMap<QString, double> &values)
{
    if (values.contains("LeftTurnSignal"))
        m_model->setLeftTurnSignal(values["LeftTurnSignal"] > 0.5);
    if (values.contains("RightTurnSignal"))
        m_model->setRightTurnSignal(values["RightTurnSignal"] > 0.5);
    if (values.contains("HighBeam"))
        m_model->setHighBeam(values["HighBeam"] > 0.5);
    if (values.contains("LowBeam"))
        m_model->setLowBeam(values["LowBeam"] > 0.5);
    if (values.contains("ABSFault"))
        m_model->setAbsFault(values["ABSFault"] > 0.5);
    if (values.contains("SeatBeltWarning"))
        m_model->setSeatBeltWarning(values["SeatBeltWarning"] > 0.5);
    if (values.contains("ParkingBrake"))
        m_model->setParkingBrake(values["ParkingBrake"] > 0.5);
    if (values.contains("DoorOpen"))
        m_model->setDoorOpen(values["DoorOpen"] > 0.5);
}
