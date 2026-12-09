#include "VolumeService.h"

#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSet>
#include <QUrl>

VolumeService::VolumeService(DockerApiClient *api,
                             NotificationManager *notifications,
                             QObject *parent)
    : QObject(parent)
    , m_api(api)
    , m_notifications(notifications)
{
}

void VolumeService::fetchVolumes()
{
    if (m_fetching) {
        return;
    }
    m_fetching = true;
    emit loadingChanged(true);

    // First fetch /volumes, then /containers to mark In Use vs Unused
    m_api->getJson(QStringLiteral("/volumes"), [this](const QJsonDocument &doc, const Docker::DockerError &err) {
        if (err.hasError() || !doc.isObject()) {
            m_fetching = false;
            emit loadingChanged(false);
            return;
        }
        const QJsonArray arr = doc.object().value(QStringLiteral("Volumes")).toArray();

        m_api->getJson(QStringLiteral("/containers/json?all=true"),
                       [this, arr](const QJsonDocument &cDoc, const Docker::DockerError &) {
            m_fetching = false;
            emit loadingChanged(false);
            QSet<QString> usedVolumes;
            if (cDoc.isArray()) {
                for (const QJsonValue &cv : cDoc.array()) {
                    const QJsonArray mounts = cv.toObject().value(QStringLiteral("Mounts")).toArray();
                    for (const QJsonValue &mv : mounts) {
                        const QJsonObject m = mv.toObject();
                        if (m.value(QStringLiteral("Type")).toString() == QStringLiteral("volume")) {
                            usedVolumes.insert(m.value(QStringLiteral("Name")).toString());
                        }
                    }
                }
            }

            QVector<Docker::VolumeSummary> out;
            out.reserve(arr.size());
            for (const QJsonValue &vv : arr) {
                const QJsonObject vo = vv.toObject();
                Docker::VolumeSummary vs;
                vs.name = vo.value(QStringLiteral("Name")).toString();
                vs.driver = vo.value(QStringLiteral("Driver")).toString();
                vs.mountpoint = vo.value(QStringLiteral("Mountpoint")).toString();
                vs.scope = vo.value(QStringLiteral("Scope")).toString();
                vs.createdAt = vo.value(QStringLiteral("CreatedAt")).toString().left(19).replace(QLatin1Char('T'), QLatin1Char(' '));
                vs.inUse = usedVolumes.contains(vs.name);
                out.append(vs);
            }
            emit volumesUpdated(out);
        });
    });
}

void VolumeService::inspectVolume(const QString &name, std::function<void(const QString &, const QString &)> callback)
{
    const QString encoded = QString::fromUtf8(QUrl::toPercentEncoding(name));
    m_api->getJson(QStringLiteral("/volumes/%1").arg(encoded),
                   [callback](const QJsonDocument &doc, const Docker::DockerError &err) {
        if (!callback) return;
        if (err.hasError()) {
            callback(QString(), err.message);
            return;
        }
        callback(QString::fromUtf8(doc.toJson(QJsonDocument::Indented)), QString());
    });
}

void VolumeService::removeVolume(const QString &name)
{
    const QString encoded = QString::fromUtf8(QUrl::toPercentEncoding(name));
    m_api->deleteResource(QStringLiteral("/volumes/%1").arg(encoded),
                          [this, name](const HttpResponse &, const Docker::DockerError &err) {
        if (err.hasError()) {
            if (m_notifications) {
                m_notifications->showToast(QStringLiteral("Failed to remove volume %1: %2").arg(name, err.message), QStringLiteral("error"));
            }
            return;
        }
        if (m_notifications) {
            m_notifications->showToast(QStringLiteral("Removed volume %1").arg(name), QStringLiteral("success"));
        }
        fetchVolumes();
    });
}

void VolumeService::pruneUnusedVolumes()
{
    m_api->postJson(QStringLiteral("/volumes/prune"), QJsonObject(),
                    [this](const QJsonDocument &doc, const Docker::DockerError &err) {
        if (err.hasError()) {
            if (m_notifications) {
                m_notifications->showToast(QStringLiteral("Failed to prune volumes: %1").arg(err.message), QStringLiteral("error"));
            }
            return;
        }
        const int deleted = doc.object().value(QStringLiteral("VolumesDeleted")).toArray().size();
        if (m_notifications) {
            m_notifications->showToast(QStringLiteral("Pruned %1 unused volume(s)").arg(deleted), QStringLiteral("success"));
        }
        fetchVolumes();
    }, 20000);
}
