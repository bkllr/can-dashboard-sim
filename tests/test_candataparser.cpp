#include <QtTest>
#include "dbcparser.h"
#include "candataparser.h"
#include "vehicledatamodel.h"

class TestCANDataParser : public QObject {
    Q_OBJECT
private slots:
    void initTestCase();
    void testDecodeSpeed();
    void testDecodeRPM();
    void testDecodeCoolant();
    void testDecodeFuel();
    void testDecodeBodySignals();
    void testClampValues();

private:
    VehicleDataModel *m_model = nullptr;
    CANDataParser *m_parser = nullptr;
};

void TestCANDataParser::initTestCase()
{
    m_model = new VehicleDataModel(this);
    m_parser = new CANDataParser(m_model, this);

    QString dbcPath = QStringLiteral(TEST_SOURCE_DIR "/dashboard/dbc/vehicle.dbc");
    bool loaded = m_parser->loadDBC(dbcPath);
    QVERIFY2(loaded, "Failed to load vehicle.dbc for CANDataParser test");
}

void TestCANDataParser::testDecodeSpeed()
{
    // Speed 60 km/h: raw = 60 / 0.05625 = 1066.67 ≈ 1067
    // 1067 = 0x042B, little-endian: data[0]=0x2B, data[1]=0x04
    char data[8] = {0};
    quint16 rawSpeed = 1067;
    data[0] = static_cast<char>(rawSpeed & 0xFF);        // 0x2B
    data[1] = static_cast<char>((rawSpeed >> 8) & 0xFF); // 0x04

    m_parser->parseFrame(0x100, QByteArray(data, 8), 8);

    // 1067 * 0.05625 = 60.01875
    QVERIFY(qAbs(m_model->speed() - 60.0) < 0.1);
}

void TestCANDataParser::testDecodeRPM()
{
    // RPM 2000: raw = 2000 / 0.25 = 8000
    // 8000 = 0x1F40, little-endian: data[2]=0x40, data[3]=0x1F
    char data[8] = {0};
    // Keep speed data for completeness
    quint16 rawSpeed = 1067;
    data[0] = static_cast<char>(rawSpeed & 0xFF);
    data[1] = static_cast<char>((rawSpeed >> 8) & 0xFF);

    quint16 rawRpm = 8000;
    data[2] = static_cast<char>(rawRpm & 0xFF);        // 0x40
    data[3] = static_cast<char>((rawRpm >> 8) & 0xFF); // 0x1F

    m_parser->parseFrame(0x100, QByteArray(data, 8), 8);

    // 8000 * 0.25 = 2000.0
    QVERIFY(qAbs(m_model->rpm() - 2000.0) < 0.1);
}

void TestCANDataParser::testDecodeCoolant()
{
    // CoolantTemp 90 C: raw = 90 - (-40) = 130
    // data[4] = 130 = 0x82
    char data[8] = {0};
    quint16 rawSpeed = 1067;
    data[0] = static_cast<char>(rawSpeed & 0xFF);
    data[1] = static_cast<char>((rawSpeed >> 8) & 0xFF);
    quint16 rawRpm = 8000;
    data[2] = static_cast<char>(rawRpm & 0xFF);
    data[3] = static_cast<char>((rawRpm >> 8) & 0xFF);

    data[4] = static_cast<char>(130); // 0x82

    m_parser->parseFrame(0x100, QByteArray(data, 8), 8);

    // 130 * 1 + (-40) = 90.0
    QVERIFY(qAbs(m_model->coolantTemp() - 90.0) < 0.1);
}

void TestCANDataParser::testDecodeFuel()
{
    // FuelLevel 50%: raw = 50 / 0.5 = 100
    // data[5] = 100 = 0x64
    char data[8] = {0};
    quint16 rawSpeed = 1067;
    data[0] = static_cast<char>(rawSpeed & 0xFF);
    data[1] = static_cast<char>((rawSpeed >> 8) & 0xFF);
    quint16 rawRpm = 8000;
    data[2] = static_cast<char>(rawRpm & 0xFF);
    data[3] = static_cast<char>((rawRpm >> 8) & 0xFF);
    data[4] = static_cast<char>(130);
    data[5] = static_cast<char>(100); // 0x64

    m_parser->parseFrame(0x100, QByteArray(data, 8), 8);

    // 100 * 0.5 = 50.0
    QVERIFY(qAbs(m_model->fuelLevel() - 50.0) < 0.1);
}

void TestCANDataParser::testDecodeBodySignals()
{
    // Body signals: data[0] = 0b00010101 = 0x15
    // bit0: LeftTurnSignal = 1
    // bit1: RightTurnSignal = 0
    // bit2: HighBeam = 1
    // bit3: LowBeam = 0
    // bit4: ABSFault = 1
    // bit5: SeatBeltWarning = 0
    // bit6: ParkingBrake = 0
    // bit7: DoorOpen = 0
    char data[8] = {0};
    data[0] = 0x15; // 0b00010101

    m_parser->parseFrame(0x200, QByteArray(data, 8), 8);

    QCOMPARE(m_model->leftTurnSignal(), true);
    QCOMPARE(m_model->rightTurnSignal(), false);
    QCOMPARE(m_model->highBeam(), true);
    QCOMPARE(m_model->lowBeam(), false);
    QCOMPARE(m_model->absFault(), true);
    QCOMPARE(m_model->seatBeltWarning(), false);
    QCOMPARE(m_model->parkingBrake(), false);
    QCOMPARE(m_model->doorOpen(), false);
}

void TestCANDataParser::testClampValues()
{
    // Encode a speed > 240 km/h, verify it's clamped to 240
    // raw = 250 / 0.05625 = 4444.44 -> 4444
    // 4444 = 0x115C, little-endian: data[0]=0x5C, data[1]=0x11
    char data[8] = {0};
    quint16 rawSpeed = 4444;
    data[0] = static_cast<char>(rawSpeed & 0xFF);        // 0x5C
    data[1] = static_cast<char>((rawSpeed >> 8) & 0xFF); // 0x11

    m_parser->parseFrame(0x100, QByteArray(data, 8), 8);

    // DBC max for VehicleSpeed is 240, so it should be clamped
    QVERIFY(m_model->speed() <= 240.0);
    QVERIFY(qAbs(m_model->speed() - 240.0) < 0.1);
}

QTEST_MAIN(TestCANDataParser)
#include "test_candataparser.moc"
