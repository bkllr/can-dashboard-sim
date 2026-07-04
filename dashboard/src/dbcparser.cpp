#include "dbcparser.h"
#include "logging.h"

#include <QFile>
#include <QTextStream>
#include <QRegularExpression>

bool DBCParser::parse(const QString &filePath)
{
    QFile file(filePath);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        LOG_ERROR("DBCParser", QString("Failed to open DBC file: %1").arg(filePath));
        return false;
    }

    QTextStream stream(&file);
    DBCMessage *currentMsg = nullptr;

    while (!stream.atEnd()) {
        QString line = stream.readLine();

        if (line.startsWith("BO_ ")) {
            if (parseMessageLine(line)) {
                // Get the last inserted message
                quint32 lastId = m_messages.lastKey();
                currentMsg = &m_messages[lastId];
            } else {
                currentMsg = nullptr;
            }
        } else if (line.trimmed().startsWith("SG_ ") && currentMsg) {
            parseSignalLine(line, *currentMsg);
        }
    }

    file.close();
    LOG_INFO("DBCParser", QString("Parsed %1 messages from %2")
             .arg(m_messages.size()).arg(filePath));
    return !m_messages.isEmpty();
}

const QMap<quint32, DBCMessage> &DBCParser::messages() const
{
    return m_messages;
}

bool DBCParser::parseMessageLine(const QString &line)
{
    // Format: BO_ <id> <name>: <dlc> <sender>
    static QRegularExpression re(R"(^BO_\s+(\d+)\s+(\w+)\s*:\s*(\d+)\s+(\w+))");
    QRegularExpressionMatch match = re.match(line);

    if (!match.hasMatch()) {
        LOG_WARN("DBCParser", QString("Failed to parse message line: %1").arg(line));
        return false;
    }

    DBCMessage msg;
    msg.canId = match.captured(1).toUInt();
    msg.name = match.captured(2);
    msg.dlc = match.captured(3).toInt();

    m_messages.insert(msg.canId, msg);
    return true;
}

bool DBCParser::parseSignalLine(const QString &line, DBCMessage &msg)
{
    // Format: SG_ <name> : <start_bit>|<length>@<endian><sign> (<factor>,<offset>) [<min>|<max>] "<unit>" <receivers>
    static QRegularExpression re(
        R"RE(\s*SG_\s+(\w+)\s*:\s*(\d+)\|(\d+)@([01])([+-])\s*\(([^,]+),([^)]+)\)\s*\[([^|]+)\|([^\]]+)\]\s*"([^"]*)")RE");
    QRegularExpressionMatch match = re.match(line);

    if (!match.hasMatch()) {
        LOG_WARN("DBCParser", QString("Failed to parse signal line: %1").arg(line));
        return false;
    }

    DBCSignal signal;
    signal.name = match.captured(1);
    signal.startBit = match.captured(2).toInt();
    signal.length = match.captured(3).toInt();
    signal.isLittleEndian = (match.captured(4) == "1");  // @1 = Intel (little-endian)
    signal.isSigned = (match.captured(5) == "-");        // - = signed
    signal.factor = match.captured(6).toDouble();
    signal.offset = match.captured(7).toDouble();
    signal.minimum = match.captured(8).toDouble();
    signal.maximum = match.captured(9).toDouble();
    signal.unit = match.captured(10);

    msg.signalList.append(signal);
    return true;
}
