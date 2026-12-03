#include "QueryHandler.hpp"
#include "Logger/Logger.hpp"
#include "DatabaseManager/DatabaseManager.hpp"
#include "InventoryController/InventoryController.hpp"
#include "PersonnelController/PersonnelController.hpp"
#include "SessionController/SessionController.hpp"
#include "TelemetryController/TelemetryController.hpp"
#include "VehicleController/VehicleController.hpp"
#include "AppState/AppState.hpp"
#include <sqlite3.h>
#include <QApplication>
#include <QMessageBox>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QDir>
#include <QSettings>
#include <memory>

int main(int argc, char *argv[])
{
    QApplication f1db_app(argc, argv);
    QApplication::setOrganizationName(QStringLiteral("F1DB"));
    QApplication::setApplicationName(QStringLiteral("F1DB"));
    QDir::setCurrent(f1db_app.applicationDirPath());

    QSettings settings;
    QString dbFile = settings.value(QStringLiteral("dbPath"), QStringLiteral("f1.db")).toString();
    if(QDir::isRelativePath(dbFile))
    {
        dbFile = QDir::current().absoluteFilePath(dbFile);
    }

    auto dbman = std::make_unique<DatabaseManager>(dbFile.toUtf8().constData());
    if(!dbman->isConnected())
    {
        QMessageBox::critical(
            nullptr,
            QStringLiteral("F1DB"),
            QStringLiteral("Cannot open database:\n%1\n\nCheck path and permissions, then restart.")
                .arg(dbFile));
        return -1;
    }

    auto qh = std::make_unique<QueryHandler>(dbman->getConnection());
    InventoryController inventoryController(*qh);
    PersonnelController personnelController(*qh);
    SessionController sessionController(*qh);
    TelemetryController telemetryController(*qh);
    VehicleController vehicleController(*qh);

    AppState appState;
    appState.setDbConnected(true);
    appState.setDbPath(dbFile);
    appState.setLogPath(QDir::current().absoluteFilePath(QStringLiteral("logfile.txt")));

    QQmlApplicationEngine engine;
    engine.rootContext()->setContextProperty("appState", &appState);
    engine.rootContext()->setContextProperty("inventoryController", &inventoryController);
    engine.rootContext()->setContextProperty("personnelController", &personnelController);
    engine.rootContext()->setContextProperty("sessionController", &sessionController);
    engine.rootContext()->setContextProperty("telemetryController", &telemetryController);
    engine.rootContext()->setContextProperty("vehicleController", &vehicleController);
    engine.loadFromModule("F1DB", "Main");

    if(engine.rootObjects().isEmpty())
    {
        return -1;
    }

    return f1db_app.exec();
}
