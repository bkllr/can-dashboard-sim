#include <QtTest>
#include "dbcparser.h"

class TestDBCParser : public QObject {
    Q_OBJECT
private slots:
    void testParseFile();
    void testMessageCount();
    void testEngineMessage();
    void testBodyMessage();
    void testSignalProperties();

private:
    DBCParser m_parser;
    bool m_parsed = false;

    void ensureParsed();
};

void TestDBCParser::ensureParsed()
{
    if (!m_parsed) {
        QString dbcPath = QStringLiteral(TEST_SOURCE_DIR "/dashboard/dbc/vehicle.dbc");
        m_parsed = m_parser.parse(dbcPath);
    }
}

void TestDBCParser::testParseFile()
{
    QString dbcPath = QStringLiteral(TEST_SOURCE_DIR "/dashboard/dbc/vehicle.dbc");
    DBCParser parser;
    bool result = parser.parse(dbcPath);
    QVERIFY2(result, "Failed to parse vehicle.dbc");
}

void TestDBCParser::testMessageCount()
{
    ensureParsed();
    QVERIFY(m_parsed);

    const auto &messages = m_parser.messages();
    QCOMPARE(messages.size(), 2);
    QVERIFY(messages.contains(256));   // 0x100
    QVERIFY(messages.contains(512));   // 0x200
}

void TestDBCParser::testEngineMessage()
{
    ensureParsed();
    QVERIFY(m_parsed);

    const auto &messages = m_parser.messages();
    QVERIFY(messages.contains(256));

    const DBCMessage &msg = messages[256];
    QCOMPARE(msg.name, QStringLiteral("EngineStatus"));
    QCOMPARE(msg.dlc, 8);
    QCOMPARE(msg.canId, static_cast<quint32>(256));
    QCOMPARE(msg.signalList.size(), 4);
}

void TestDBCParser::testBodyMessage()
{
    ensureParsed();
    QVERIFY(m_parsed);

    const auto &messages = m_parser.messages();
    QVERIFY(messages.contains(512));

    const DBCMessage &msg = messages[512];
    QCOMPARE(msg.name, QStringLiteral("BodyStatus"));
    QCOMPARE(msg.dlc, 8);
    QCOMPARE(msg.canId, static_cast<quint32>(512));
    QCOMPARE(msg.signalList.size(), 8);
}

void TestDBCParser::testSignalProperties()
{
    ensureParsed();
    QVERIFY(m_parsed);

    const auto &messages = m_parser.messages();
    const DBCMessage &engineMsg = messages[256];

    // Find VehicleSpeed signal
    const DBCSignal *speedSig = nullptr;
    const DBCSignal *rpmSig = nullptr;
    const DBCSignal *coolantSig = nullptr;
    const DBCSignal *fuelSig = nullptr;

    for (const auto &sig : engineMsg.signalList) {
        if (sig.name == "VehicleSpeed") speedSig = &sig;
        else if (sig.name == "EngineRPM") rpmSig = &sig;
        else if (sig.name == "CoolantTemp") coolantSig = &sig;
        else if (sig.name == "FuelLevel") fuelSig = &sig;
    }

    // VehicleSpeed: startBit=0, length=16, littleEndian, unsigned, factor=0.05625, offset=0
    QVERIFY(speedSig != nullptr);
    QCOMPARE(speedSig->startBit, 0);
    QCOMPARE(speedSig->length, 16);
    QCOMPARE(speedSig->isLittleEndian, true);
    QCOMPARE(speedSig->isSigned, false);
    QCOMPARE(speedSig->factor, 0.05625);
    QCOMPARE(speedSig->offset, 0.0);

    // EngineRPM: startBit=16, length=16, factor=0.25
    QVERIFY(rpmSig != nullptr);
    QCOMPARE(rpmSig->startBit, 16);
    QCOMPARE(rpmSig->length, 16);
    QCOMPARE(rpmSig->factor, 0.25);

    // CoolantTemp: startBit=32, length=8, factor=1, offset=-40
    QVERIFY(coolantSig != nullptr);
    QCOMPARE(coolantSig->startBit, 32);
    QCOMPARE(coolantSig->length, 8);
    QCOMPARE(coolantSig->factor, 1.0);
    QCOMPARE(coolantSig->offset, -40.0);

    // FuelLevel: startBit=40, length=8, factor=0.5
    QVERIFY(fuelSig != nullptr);
    QCOMPARE(fuelSig->startBit, 40);
    QCOMPARE(fuelSig->length, 8);
    QCOMPARE(fuelSig->factor, 0.5);

    // LeftTurnSignal in BodyStatus: startBit=0, length=1
    const DBCMessage &bodyMsg = messages[512];
    const DBCSignal *leftTurnSig = nullptr;
    for (const auto &sig : bodyMsg.signalList) {
        if (sig.name == "LeftTurnSignal") {
            leftTurnSig = &sig;
            break;
        }
    }
    QVERIFY(leftTurnSig != nullptr);
    QCOMPARE(leftTurnSig->startBit, 0);
    QCOMPARE(leftTurnSig->length, 1);
}

QTEST_MAIN(TestDBCParser)
#include "test_dbcparser.moc"
