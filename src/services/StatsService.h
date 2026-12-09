#pragma once

#include "docker/DockerApiClient.h"

#include <QHash>
#include <QObject>
#include <QStringList>

struct ContainerResourceSample {
    double cpuPercent = 0.0;
    qint64 memUsageBytes = 0;
    qint64 memLimitBytes = 0;
};

class StatsService : public QObject
{
    Q_OBJECT
public:
    explicit StatsService(DockerApiClient *api, QObject *parent = nullptr);

    void pollContainerStats(const QStringList &runningContainerIds);
    void fetchSystemDiskUsage();

    ContainerResourceSample sampleFor(const QString &containerId) const;

signals:
    void containerStatUpdated(const QString &containerId, double cpuPercent, qint64 memUsageBytes, qint64 memLimitBytes);
    void diskUsageUpdated(qint64 totalBytes, qint64 reclaimableBytes, int volumesCount, int networksCount);

private:
    DockerApiClient *m_api = nullptr;
    QHash<QString, ContainerResourceSample> m_samples;
    QSet<QString> m_inFlight;
};
