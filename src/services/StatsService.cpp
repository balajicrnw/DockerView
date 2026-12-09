#include "StatsService.h"

#include <QJsonArray>
#include <QJsonObject>

StatsService::StatsService(DockerApiClient *api, QObject *parent)
    : QObject(parent)
    , m_api(api)
{
}

ContainerResourceSample StatsService::sampleFor(const QString &containerId) const
{
    return m_samples.value(containerId);
}

void StatsService::pollContainerStats(const QStringList &runningContainerIds)
{
    for (const QString &id : runningContainerIds) {
        if (m_inFlight.contains(id)) {
            continue;
        }
        m_inFlight.insert(id);
        m_api->getJson(QStringLiteral("/containers/%1/stats?stream=false").arg(id),
                       [this, id](const QJsonDocument &doc, const Docker::DockerError &err) {
            m_inFlight.remove(id);
            if (err.hasError() || !doc.isObject()) {
                return;
            }
            const QJsonObject obj = doc.object();

            const QJsonObject cpuStats = obj.value(QStringLiteral("cpu_stats")).toObject();
            const QJsonObject preCpuStats = obj.value(QStringLiteral("precpu_stats")).toObject();

            const double cpuTotal = cpuStats.value(QStringLiteral("cpu_usage")).toObject().value(QStringLiteral("total_usage")).toDouble();
            const double preCpuTotal = preCpuStats.value(QStringLiteral("cpu_usage")).toObject().value(QStringLiteral("total_usage")).toDouble();
            const double sysTotal = cpuStats.value(QStringLiteral("system_cpu_usage")).toDouble();
            const double preSysTotal = preCpuStats.value(QStringLiteral("system_cpu_usage")).toDouble();

            double onlineCpus = cpuStats.value(QStringLiteral("online_cpus")).toDouble();
            if (onlineCpus <= 0.0) {
                onlineCpus = static_cast<double>(cpuStats.value(QStringLiteral("cpu_usage")).toObject().value(QStringLiteral("percpu_usage")).toArray().size());
            }
            if (onlineCpus <= 0.0) {
                onlineCpus = 1.0;
            }

            const double cpuDelta = cpuTotal - preCpuTotal;
            const double sysDelta = sysTotal - preSysTotal;
            double cpuPct = 0.0;
            if (sysDelta > 0.0 && cpuDelta > 0.0) {
                cpuPct = (cpuDelta / sysDelta) * onlineCpus * 100.0;
            }

            const QJsonObject memStats = obj.value(QStringLiteral("memory_stats")).toObject();
            const qint64 memUsage = static_cast<qint64>(memStats.value(QStringLiteral("usage")).toDouble());
            const qint64 cache = static_cast<qint64>(memStats.value(QStringLiteral("stats")).toObject().value(QStringLiteral("cache")).toDouble());
            const qint64 inactiveFile = static_cast<qint64>(memStats.value(QStringLiteral("stats")).toObject().value(QStringLiteral("inactive_file")).toDouble());
            const qint64 effectiveMem = qMax<qint64>(0, memUsage - (cache > 0 ? cache : inactiveFile));
            const qint64 memLimit = static_cast<qint64>(memStats.value(QStringLiteral("limit")).toDouble());

            m_samples.insert(id, {cpuPct, effectiveMem, memLimit});
            emit containerStatUpdated(id, cpuPct, effectiveMem, memLimit);
        }, 8000);
    }
}

void StatsService::fetchSystemDiskUsage()
{
    m_api->getJson(QStringLiteral("/system/df"), [this](const QJsonDocument &doc, const Docker::DockerError &err) {
        if (err.hasError() || !doc.isObject()) {
            return;
        }
        const QJsonObject obj = doc.object();
        qint64 totalBytes = 0;
        qint64 reclaimable = 0;

        const QJsonArray images = obj.value(QStringLiteral("Images")).toArray();
        for (const QJsonValue &v : images) {
            const QJsonObject im = v.toObject();
            totalBytes += static_cast<qint64>(im.value(QStringLiteral("Size")).toDouble());
        }

        const QJsonArray volumes = obj.value(QStringLiteral("Volumes")).toArray();
        for (const QJsonValue &v : volumes) {
            const QJsonObject vol = v.toObject().value(QStringLiteral("UsageData")).toObject();
            const qint64 sz = static_cast<qint64>(vol.value(QStringLiteral("Size")).toDouble());
            if (sz > 0) {
                totalBytes += sz;
                if (vol.value(QStringLiteral("RefCount")).toInt() == 0) {
                    reclaimable += sz;
                }
            }
        }

        const QJsonArray containers = obj.value(QStringLiteral("Containers")).toArray();
        for (const QJsonValue &v : containers) {
            totalBytes += static_cast<qint64>(v.toObject().value(QStringLiteral("SizeRw")).toDouble());
        }

        // Also fetch network count separately since /system/df doesn't include networks
        m_api->getJson(QStringLiteral("/networks"), [this, totalBytes, reclaimable, volCount = volumes.size()](const QJsonDocument &netDoc, const Docker::DockerError &netErr) {
            const int netCount = (!netErr.hasError() && netDoc.isArray()) ? netDoc.array().size() : 0;
            emit diskUsageUpdated(totalBytes, reclaimable, volCount, netCount);
        });
    }, 10000);
}
