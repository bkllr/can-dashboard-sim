#pragma once
#include <QObject>
#include <QFile>
#include <QElapsedTimer>
#include "dbcparser.h"

class VehicleDataModel;

class CANDataParser : public QObject {
    Q_OBJECT
public:
    explicit CANDataParser(VehicleDataModel *model, QObject *parent = nullptr);

    bool loadDBC(const QString &filePath);
    void setRecordFile(const QString &path);

public slots:
    void parseFrame(quint32 canId, QByteArray data, quint8 dlc);

private:
    double extractSignalValue(const QByteArray &data, const DBCSignal &signal);
    void applyEngineStatus(const QMap<QString, double> &values);
    void applyBodyStatus(const QMap<QString, double> &values);

    DBCParser m_dbcParser;
    VehicleDataModel *m_model;

    // ASC recording
    QFile *m_recordFile = nullptr;
    QElapsedTimer m_recordTimer;
    bool m_recording = false;
};
