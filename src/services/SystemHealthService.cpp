#include "SystemHealthService.h"

#include <QJsonObject>

SystemHealthService::SystemHealthService(DockerApiClient *api,
                                         NotificationManager *notifications,
                                         QObject *parent)
    : QObject(parent)
    , m_api(api)
    , m_notifications(notifications)
{
    m_pollTimer.setInterval(5000);
    connect(&m_pollTimer, &QTimer::timeout, this, &SystemHealthService::checkNow);
    m_pollTimer.start();

    QTimer::singleShot(50, this, &SystemHealthService::checkNow);
}

void SystemHealthService::checkNow()
{
    if (m_checking) {
        return;
    }
    m_checking = true;
    emit stateChanged();

    m_api->ping([this](const HttpResponse &resp, const Docker::DockerError &err) {
        if (err.hasError() || resp.statusCode != 200) {
            m_checking = false;
            m_info.connected = false;
            m_errorMessage = err.hasError()
                                 ? err.message
                                 : QStringLiteral("Docker Engine ping failed (HTTP %1)").arg(resp.statusCode);
            if (m_notifications) {
                m_notifications->showBanner(m_errorMessage, QStringLiteral("error"));
            }
            emit stateChanged();
            return;
        }
        fetchVersionAndInfo();
    });
}

void SystemHealthService::fetchVersionAndInfo()
{
    m_api->getJson(QStringLiteral("/info"), [this](const QJsonDocument &doc, const Docker::DockerError &err) {
        m_checking = false;
        if (err.hasError() || !doc.isObject()) {
            m_info.connected = false;
            m_errorMessage = err.hasError() ? err.message : QStringLiteral("Failed to read Docker Engine /info.");
            if (m_notifications) {
                m_notifications->showBanner(m_errorMessage, QStringLiteral("error"));
            }
            emit stateChanged();
            return;
        }

        const QJsonObject obj = doc.object();
        const bool wasConnected = m_info.connected;
        m_info.connected = true;
        m_info.version = obj.value(QStringLiteral("ServerVersion")).toString();
        m_info.os = obj.value(QStringLiteral("OperatingSystem")).toString();
        m_info.architecture = obj.value(QStringLiteral("Architecture")).toString();
        m_info.kernelVersion = obj.value(QStringLiteral("KernelVersion")).toString();
        m_info.dockerRootDir = obj.value(QStringLiteral("DockerRootDir")).toString();
        m_info.containersTotal = obj.value(QStringLiteral("Containers")).toInt();
        m_info.containersRunning = obj.value(QStringLiteral("ContainersRunning")).toInt();
        m_info.containersPaused = obj.value(QStringLiteral("ContainersPaused")).toInt();
        m_info.containersStopped = obj.value(QStringLiteral("ContainersStopped")).toInt();
        m_info.imagesCount = obj.value(QStringLiteral("Images")).toInt();
        m_info.cpuCount = obj.value(QStringLiteral("NCPU")).toInt();
        m_info.memoryTotalBytes = static_cast<qint64>(obj.value(QStringLiteral("MemTotal")).toDouble());
        m_errorMessage.clear();

        if (m_notifications) {
            m_notifications->clearBanner();
            if (!wasConnected) {
                m_notifications->showToast(
                    QStringLiteral("Connected to Docker Engine %1").arg(m_info.version),
                    QStringLiteral("success"));
            }
        }

        emit stateChanged();
        emit engineInfoUpdated(m_info);
    });
}
