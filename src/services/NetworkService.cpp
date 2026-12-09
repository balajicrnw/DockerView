#include "NetworkService.h"

#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>

NetworkService::NetworkService(DockerApiClient *api,
                               NotificationManager *notifications,
                               QObject *parent)
    : QObject(parent)
    , m_api(api)
    , m_notifications(notifications)
{
}

void NetworkService::fetchNetworks()
{
    if (m_fetching) {
        return;
    }
    m_fetching = true;
    emit loadingChanged(true);

    m_api->getJson(QStringLiteral("/networks"), [this](const QJsonDocument &doc, const Docker::DockerError &err) {
        m_fetching = false;
        emit loadingChanged(false);
        if (err.hasError() || !doc.isArray()) {
            return;
        }
        QVector<Docker::NetworkSummary> out;
        const QJsonArray arr = doc.array();
        out.reserve(arr.size());
        for (const QJsonValue &val : arr) {
            const QJsonObject o = val.toObject();
            Docker::NetworkSummary ns;
            ns.id = o.value(QStringLiteral("Id")).toString();
            ns.shortId = ns.id.left(12);
            ns.name = o.value(QStringLiteral("Name")).toString();
            ns.driver = o.value(QStringLiteral("Driver")).toString();
            ns.scope = o.value(QStringLiteral("Scope")).toString();
            ns.internal = o.value(QStringLiteral("Internal")).toBool();

            const QJsonObject containers = o.value(QStringLiteral("Containers")).toObject();
            for (auto it = containers.begin(); it != containers.end(); ++it) {
                const QString cname = it.value().toObject().value(QStringLiteral("Name")).toString();
                if (!cname.isEmpty()) {
                    ns.connectedContainers.append(cname);
                }
            }
            out.append(ns);
        }
        emit networksUpdated(out);
    });
}

void NetworkService::inspectNetwork(const QString &id, std::function<void(const QString &, const QString &)> callback)
{
    m_api->getJson(QStringLiteral("/networks/%1").arg(id),
                   [callback](const QJsonDocument &doc, const Docker::DockerError &err) {
        if (!callback) return;
        if (err.hasError()) {
            callback(QString(), err.message);
            return;
        }
        callback(QString::fromUtf8(doc.toJson(QJsonDocument::Indented)), QString());
    });
}

void NetworkService::createNetwork(const QString &name, const QString &driver)
{
    const QString trimmed = name.trimmed();
    if (trimmed.isEmpty()) {
        if (m_notifications) {
            m_notifications->showToast(QStringLiteral("Network name cannot be empty"), QStringLiteral("warning"));
        }
        return;
    }
    QJsonObject payload;
    payload.insert(QStringLiteral("Name"), trimmed);
    payload.insert(QStringLiteral("Driver"), driver.isEmpty() ? QStringLiteral("bridge") : driver);
    payload.insert(QStringLiteral("CheckDuplicate"), true);

    m_api->postJson(QStringLiteral("/networks/create"), payload,
                    [this, trimmed](const QJsonDocument &, const Docker::DockerError &err) {
        if (err.hasError()) {
            if (m_notifications) {
                m_notifications->showToast(QStringLiteral("Failed to create network: %1").arg(err.message), QStringLiteral("error"));
            }
            return;
        }
        if (m_notifications) {
            m_notifications->showToast(QStringLiteral("Created network %1").arg(trimmed), QStringLiteral("success"));
        }
        fetchNetworks();
    });
}

void NetworkService::removeNetwork(const QString &id, const QString &name)
{
    m_api->deleteResource(QStringLiteral("/networks/%1").arg(id),
                          [this, name](const HttpResponse &, const Docker::DockerError &err) {
        if (err.hasError()) {
            if (m_notifications) {
                m_notifications->showToast(QStringLiteral("Failed to remove network %1: %2").arg(name, err.message), QStringLiteral("error"));
            }
            return;
        }
        if (m_notifications) {
            m_notifications->showToast(QStringLiteral("Removed network %1").arg(name), QStringLiteral("success"));
        }
        fetchNetworks();
    });
}
