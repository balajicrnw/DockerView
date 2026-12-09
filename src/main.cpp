#include <QGuiApplication>
#include <QQmlApplicationEngine>
#include <QQmlEngine>
#include <QQuickStyle>

#include "app/ClipboardHelper.h"
#include "app/NotificationManager.h"
#include "docker/DockerApiClient.h"
#include "models/ComposeProjectModel.h"
#include "models/ContainerListModel.h"
#include "models/DashboardViewModel.h"
#include "models/ImageListModel.h"
#include "models/LogListModel.h"
#include "models/NetworkListModel.h"
#include "models/TerminalViewModel.h"
#include "models/VolumeListModel.h"
#include "services/ComposeService.h"
#include "services/ContainerService.h"
#include "services/ExecTerminalService.h"
#include "services/ImageService.h"
#include "services/LogStreamService.h"
#include "services/NetworkService.h"
#include "services/StatsService.h"
#include "services/SystemHealthService.h"
#include "services/VolumeService.h"

int main(int argc, char *argv[])
{
    QGuiApplication app(argc, argv);
    app.setApplicationName(QStringLiteral("DockView"));
    app.setApplicationVersion(QStringLiteral("0.1.0"));
    app.setOrganizationName(QStringLiteral("DockView"));

    QQuickStyle::setStyle(QStringLiteral("Basic"));

    ClipboardHelper clipboardHelper;
    NotificationManager notificationManager;
    DockerApiClient dockerApi;
    SystemHealthService systemHealth(&dockerApi, &notificationManager);
    ContainerService containerService(&dockerApi, &notificationManager);
    StatsService statsService(&dockerApi);
    LogStreamService logStreamService(&dockerApi);
    ImageService imageService(&dockerApi, &notificationManager);
    VolumeService volumeService(&dockerApi, &notificationManager);
    NetworkService networkService(&dockerApi, &notificationManager);
    ComposeService composeService(&notificationManager);
    ExecTerminalService execTerminalService(&dockerApi);
    ContainerListModel containerModel(&containerService, &statsService);
    DashboardViewModel dashboardVM(&systemHealth, &containerService, &statsService);
    LogListModel logModel(&logStreamService, &notificationManager);
    ImageListModel imageModel(&imageService, &notificationManager);
    VolumeListModel volumeModel(&volumeService);
    NetworkListModel networkModel(&networkService);
    ComposeProjectModel composeModel(&composeService, &containerService);
    TerminalViewModel terminalVM(&execTerminalService, &notificationManager);

    qmlRegisterSingletonInstance("DockView", 1, 0, "ClipboardHelper", &clipboardHelper);
    qmlRegisterSingletonInstance("DockView", 1, 0, "NotificationManager", &notificationManager);
    qmlRegisterSingletonInstance("DockView", 1, 0, "SystemHealth", &systemHealth);
    qmlRegisterSingletonInstance("DockView", 1, 0, "ContainerModel", &containerModel);
    qmlRegisterSingletonInstance("DockView", 1, 0, "Dashboard", &dashboardVM);
    qmlRegisterSingletonInstance("DockView", 1, 0, "LogModel", &logModel);
    qmlRegisterSingletonInstance("DockView", 1, 0, "ImageModel", &imageModel);
    qmlRegisterSingletonInstance("DockView", 1, 0, "VolumeModel", &volumeModel);
    qmlRegisterSingletonInstance("DockView", 1, 0, "NetworkModel", &networkModel);
    qmlRegisterSingletonInstance("DockView", 1, 0, "ComposeModel", &composeModel);
    qmlRegisterSingletonInstance("DockView", 1, 0, "TerminalVM", &terminalVM);

    QQmlApplicationEngine engine;
    QObject::connect(
        &engine,
        &QQmlApplicationEngine::objectCreationFailed,
        &app,
        []() { QCoreApplication::exit(-1); },
        Qt::QueuedConnection);

    engine.loadFromModule("DockView", "Main");

    return app.exec();
}
