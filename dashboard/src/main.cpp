#include <QGuiApplication>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QThread>
#include <QCommandLineParser>
#include <QQuickWindow>
#include <QTimer>
#include <QEvent>
#include <QKeyEvent>
#include <QDir>
#include <QDateTime>
#include <QQuickItem>

#include "vehicledatamodel.h"
#include "candataparser.h"
#include "canreader.h"
#include "obdmanager.h"
#include "logging.h"

// Event filter for F12 screenshot
class ScreenshotFilter : public QObject {
    Q_OBJECT
public:
    explicit ScreenshotFilter(QObject *parent = nullptr) : QObject(parent) {}

protected:
    bool eventFilter(QObject *obj, QEvent *event) override {
        if (event->type() == QEvent::KeyPress) {
            QKeyEvent *keyEvent = static_cast<QKeyEvent *>(event);
            if (keyEvent->key() == Qt::Key_F12) {
                QQuickWindow *window = qobject_cast<QQuickWindow *>(obj);
                if (window) {
                    QImage image = window->grabWindow();
                    QString filename = QString("screenshot_%1.png")
                        .arg(QDateTime::currentDateTime().toString("yyyyMMdd_hhmmss"));
                    QString path = QDir::currentPath() + "/" + filename;
                    if (image.save(path)) {
                        LOG_INFO("Screenshot", QString("Saved: %1").arg(path));
                    } else {
                        LOG_ERROR("Screenshot", QString("Failed to save: %1").arg(path));
                    }
                }
                return true;
            }
        }
        return QObject::eventFilter(obj, event);
    }
};

int main(int argc, char *argv[])
{
    QGuiApplication app(argc, argv);
    app.setApplicationName("VehicleDashboard");
    app.setApplicationVersion("1.0.0");

    // Command line parser
    QCommandLineParser parser;
    parser.setApplicationDescription("Vehicle Dashboard - CAN Bus Monitor");
    parser.addHelpOption();
    parser.addVersionOption();

    QCommandLineOption interfaceOption(
        QStringList() << "i" << "interface",
        "CAN interface name (default: vcan0)",
        "interface", "vcan0");
    parser.addOption(interfaceOption);

    QCommandLineOption dbcOption(
        QStringList() << "d" << "dbc",
        "Path to DBC file (default: built-in resource)",
        "dbc", "");
    parser.addOption(dbcOption);

    QCommandLineOption themeOption(
        QStringList() << "t" << "theme",
        "UI theme: sport or eco (default: sport)",
        "theme", "sport");
    parser.addOption(themeOption);

    QCommandLineOption recordOption(
        QStringList() << "r" << "record",
        "Record CAN frames to ASC file",
        "record", "");
    parser.addOption(recordOption);

    parser.process(app);

    QString canInterface = parser.value(interfaceOption);
    QString dbcPath = parser.value(dbcOption);
    QString theme = parser.value(themeOption);
    QString recordPath = parser.value(recordOption);

    // Use built-in resource DBC if no path specified
    if (dbcPath.isEmpty()) {
        dbcPath = ":/Dashboard/dbc/vehicle.dbc";
    }

    LOG_INFO("Main", QString("Starting dashboard - interface: %1, theme: %2")
             .arg(canInterface, theme));

    // Create the data model
    VehicleDataModel *model = new VehicleDataModel(&app);

    // Create CAN data parser and load DBC
    CANDataParser *dataParser = new CANDataParser(model, &app);
    if (!dataParser->loadDBC(dbcPath)) {
        LOG_ERROR("Main", "Failed to load DBC file, continuing without signal decoding");
    }

    // Set up ASC recording if requested
    if (!recordPath.isEmpty()) {
        dataParser->setRecordFile(recordPath);
    }

    // Create worker thread for CAN reader
    QThread *workerThread = new QThread(&app);
    workerThread->setObjectName("CANReaderThread");

    // Create CAN reader and move to worker thread
    CANReader *reader = new CANReader(canInterface);
    reader->moveToThread(workerThread);

    // Connect signals
    QObject::connect(workerThread, &QThread::started, reader, &CANReader::start);
    QObject::connect(reader, &CANReader::frameReceived, dataParser, &CANDataParser::parseFrame,
                     Qt::QueuedConnection);
    QObject::connect(reader, &CANReader::connectionLost, model, [model]() {
        model->setCanConnected(false);
        model->addLogEntry("CAN connection lost");
    }, Qt::QueuedConnection);
    QObject::connect(reader, &CANReader::errorOccurred, model, [model](const QString &msg) {
        model->setLastError(msg);
    }, Qt::QueuedConnection);

    // Cleanup on thread finish
    QObject::connect(workerThread, &QThread::finished, reader, &QObject::deleteLater);

    // Create QML engine
    QQmlApplicationEngine engine;
    engine.rootContext()->setContextProperty("vehicleData", model);
    engine.rootContext()->setContextProperty("appTheme", theme);

    // Create OBD-II manager
    OBDManager *obdManager = new OBDManager(canInterface, &app);
    engine.rootContext()->setContextProperty("obdManager", obdManager);

    // Connect OBD-II signals to model
    QObject::connect(obdManager, &OBDManager::dtcReceived, model,
                     [model](const QStringList &codes, int count) {
        model->setDtcCodes(codes, count);
    });
    QObject::connect(obdManager, &OBDManager::responseReceived, model,
                     [model](int mode, const QString &data) {
        model->setLastObdResponse(QString("Mode 0x%1: %2").arg(mode, 2, 16, QChar('0')).arg(data));
    });
    QObject::connect(obdManager, &OBDManager::diagnosticTimeout, model,
                     [model]() {
        model->addLogEntry("[OBD-II] Diagnostic request timed out");
        model->setDiagnosticActive(false);
    });
    QObject::connect(obdManager, &OBDManager::obdError, model,
                     [model](const QString &msg) {
        model->addLogEntry(QString("[OBD-II ERROR] %1").arg(msg));
    });

    // Start OBD manager
    obdManager->start();

    // Load QML
    const QUrl url(u"qrc:/Dashboard/qml/Dashboard.qml"_qs);
    QObject::connect(&engine, &QQmlApplicationEngine::objectCreated, &app,
                     [url](QObject *obj, const QUrl &objUrl) {
        if (!obj && url == objUrl)
            QCoreApplication::exit(-1);
    }, Qt::QueuedConnection);

    engine.load(url);

    // Install screenshot event filter on the window
    if (!engine.rootObjects().isEmpty()) {
        QObject *rootObject = engine.rootObjects().first();
        QQuickWindow *window = qobject_cast<QQuickWindow *>(rootObject);
        if (window) {
            ScreenshotFilter *filter = new ScreenshotFilter(window);
            window->installEventFilter(filter);
        }
    }

    // Start the CAN reader thread
    workerThread->start();
    LOG_INFO("Main", "CAN reader thread started");

    // Application exit cleanup
    QObject::connect(&app, &QCoreApplication::aboutToQuit, [&]() {
        LOG_INFO("Main", "Shutting down...");
        reader->stop();
        obdManager->stop();
        workerThread->quit();
        workerThread->wait(3000);
        LOG_INFO("Main", "Shutdown complete");
    });

    return app.exec();
}

#include "main.moc"
