#pragma once
#include <QString>
#include <QVector>
#include <QMap>

struct DBCSignal {
    QString name;
    int startBit;
    int length;
    bool isLittleEndian;  // true=Intel(@1), false=Motorola(@0)
    bool isSigned;        // true=signed(-), false=unsigned(+)
    double factor;
    double offset;
    double minimum;
    double maximum;
    QString unit;
};

struct DBCMessage {
    quint32 canId;
    QString name;
    int dlc;
    QVector<DBCSignal> signalList;
};

class DBCParser {
public:
    bool parse(const QString &filePath);
    const QMap<quint32, DBCMessage> &messages() const;

private:
    QMap<quint32, DBCMessage> m_messages;
    bool parseMessageLine(const QString &line);
    bool parseSignalLine(const QString &line, DBCMessage &msg);
};
