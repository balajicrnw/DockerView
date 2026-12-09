#include "ContainerService.h"

#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSet>

ContainerService::ContainerService(DockerApiClient *api,
                                   NotificationManager *notifications,
                                   QObject *parent)
    : QObject(parent)
    , m_api(api)
    , m_notifications(notifications)
{
}

QVector<Docker::ContainerSummary> ContainerService::parseContainersJson(const QByteArray &jsonBytes)
{
    QVector<Docker::ContainerSummary> result;
    const QJsonDocument doc = QJsonDocument::fromJson(jsonBytes);
    if (!doc.isArray()) {
        return result;
    }

    const QJsonArray arr = doc.array();
    result.reserve(arr.size());

    for (const QJsonValue &val : arr) {
        if (!val.isObject()) {
            continue;
        }
        const QJsonObject obj = val.toObject();
        Docker::ContainerSummary c;
        c.id = obj.value(QStringLiteral("Id")).toString();
        c.shortId = c.id.left(12);

        const QJsonArray names = obj.value(QStringLiteral("Names")).toArray();
        if (!names.isEmpty()) {
            c.name = names.first().toString();
            if (c.name.startsWith(QLatin1Char('/'))) {
                c.name.remove(0, 1);
            }
        } else {
            c.name = c.shortId;
        }

        c.image = obj.value(QStringLiteral("Image")).toString();
        c.state = obj.value(QStringLiteral("State")).toString().toLower();
        c.status = obj.value(QStringLiteral("Status")).toString();
        c.created = static_cast<qint64>(obj.value(QStringLiteral("Created")).toDouble());

        // Format port mappings concisely, deduplicating IPv4/IPv6 duplicates
        const QJsonArray ports = obj.value(QStringLiteral("Ports")).toArray();
        QStringList portParts;
        QSet<QString> seenPorts;
        for (const QJsonValue &pv : ports) {
            const QJsonObject p = pv.toObject();
            const int privPort = p.value(QStringLiteral("PrivatePort")).toInt();
            const int pubPort = p.value(QStringLiteral("PublicPort")).toInt();
            const QString type = p.value(QStringLiteral("Type")).toString(QStringLiteral("tcp"));
            QString formatted;
            if (pubPort > 0) {
                formatted = QStringLiteral("%1:%2/%3").arg(pubPort).arg(privPort).arg(type);
            } else if (privPort > 0) {
                formatted = QStringLiteral("%1/%2").arg(privPort).arg(type);
            }
            if (!formatted.isEmpty() && !seenPorts.contains(formatted)) {
                seenPorts.insert(formatted);
                portParts.append(formatted);
            }
        }
        c.portsText = portParts.join(QStringLiteral(", "));

        const QJsonObject labels = obj.value(QStringLiteral("Labels")).toObject();
        c.composeProject = labels.value(QStringLiteral("com.docker.compose.project")).toString();
        c.composeService = labels.value(QStringLiteral("com.docker.compose.service")).toString();
        c.composeConfigFiles = labels.value(QStringLiteral("com.docker.compose.project.config_files")).toString();
        c.composeWorkingDir = labels.value(QStringLiteral("com.docker.compose.project.working_dir")).toString();

        result.append(c);
    }
    return result;
}

bool ContainerService::isContainerBusy(const QString &id) const
{
    return m_pendingActions.contains(id);
}

QString ContainerService::pendingActionFor(const QString &id) const
{
    return m_pendingActions.value(id);
}

void ContainerService::fetchContainers(std::function<void(const QVector<Docker::ContainerSummary> &)> onSuccess)
{
    if (m_fetching) {
        return;
    }
    m_fetching = true;
    emit loadingChanged(true);

    m_api->getJson(QStringLiteral("/containers/json?all=true"),
                   [this, onSuccess](const QJsonDocument &doc, const Docker::DockerError &err) {
        m_fetching = false;
        emit loadingChanged(false);

        if (err.hasError() || !doc.isArray()) {
            return;
        }
        const QVector<Docker::ContainerSummary> list = parseContainersJson(doc.toJson(QJsonDocument::Compact));
        emit containersUpdated(list);
        if (onSuccess) {
            onSuccess(list);
        }
    });
}

void ContainerService::runSimpleAction(const QString &id,
                                       const QString &endpoint,
                                       const QString &verb,
                                       const QString &pendingLabel,
                                       const QString &name,
                                       bool isDelete)
{
    if (id.isEmpty() || m_pendingActions.contains(id)) {
        return;
    }

    m_pendingActions.insert(id, pendingLabel);
    emit containerBusyChanged(id, true, pendingLabel);

    auto handler = [this, id, verb, name](const HttpResponse &, const Docker::DockerError &err) {
        m_pendingActions.remove(id);
        emit containerBusyChanged(id, false, QString());

        if (err.hasError()) {
            const QString msg = QStringLiteral("Failed to %1 %2: %3").arg(verb.toLower(), name, err.message);
            if (m_notifications) {
                m_notifications->showToast(msg, QStringLiteral("error"), 5000);
            }
            emit actionError(name, err.message);
            return;
        }
        if (m_notifications) {
            m_notifications->showToast(
                QStringLiteral("%1: %2").arg(verb, name),
                QStringLiteral("success"));
        }
        emit actionCompleted();
    };

    if (isDelete) {
        m_api->deleteResource(endpoint, handler, 20000);
    } else {
        m_api->postEmpty(endpoint, handler, 20000);
    }
}

void ContainerService::startContainer(const QString &id, const QString &name)
{
    runSimpleAction(id, QStringLiteral("/containers/%1/start").arg(id), QStringLiteral("Started"), QStringLiteral("Starting..."), name);
}

void ContainerService::stopContainer(const QString &id, const QString &name)
{
    runSimpleAction(id, QStringLiteral("/containers/%1/stop").arg(id), QStringLiteral("Stopped"), QStringLiteral("Stopping..."), name);
}

void ContainerService::restartContainer(const QString &id, const QString &name)
{
    runSimpleAction(id, QStringLiteral("/containers/%1/restart").arg(id), QStringLiteral("Restarted"), QStringLiteral("Restarting..."), name);
}

void ContainerService::pauseContainer(const QString &id, const QString &name)
{
    runSimpleAction(id, QStringLiteral("/containers/%1/pause").arg(id), QStringLiteral("Paused"), QStringLiteral("Pausing..."), name);
}

void ContainerService::unpauseContainer(const QString &id, const QString &name)
{
    runSimpleAction(id, QStringLiteral("/containers/%1/unpause").arg(id), QStringLiteral("Unpaused"), QStringLiteral("Resuming..."), name);
}

void ContainerService::removeContainer(const QString &id, const QString &name, bool force)
{
    const QString endpoint = QStringLiteral("/containers/%1?force=%2").arg(id, force ? QStringLiteral("true") : QStringLiteral("false"));
    runSimpleAction(id, endpoint, QStringLiteral("Removed"), QStringLiteral("Removing..."), name, true);
}

void ContainerService::inspectContainer(const QString &id,
                                        std::function<void(const QString &, const QString &)> callback)
{
    m_api->getJson(QStringLiteral("/containers/%1/json").arg(id),
                   [callback](const QJsonDocument &doc, const Docker::DockerError &err) {
        if (!callback) {
            return;
        }
        if (err.hasError()) {
            callback(QString(), err.message);
            return;
        }
        callback(QString::fromUtf8(doc.toJson(QJsonDocument::Indented)), QString());
    });
}
