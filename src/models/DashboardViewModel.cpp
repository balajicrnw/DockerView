#include "DashboardViewModel.h"
#include "ContainerListModel.h"

#include <QDateTime>
#include <algorithm>

DashboardViewModel::DashboardViewModel(SystemHealthService *health,
                                       ContainerService *containers,
                                       StatsService *stats,
                                       QObject *parent)
    : QObject(parent)
    , m_health(health)
    , m_containers(containers)
    , m_stats(stats)
{
    connect(m_health, &SystemHealthService::engineInfoUpdated,
            this, &DashboardViewModel::onEngineInfoUpdated);
    connect(m_containers, &ContainerService::containersUpdated,
            this, &DashboardViewModel::onContainersUpdated);
    connect(m_containers, &ContainerService::loadingChanged,
            this, &DashboardViewModel::loadingChanged);
    connect(m_stats, &StatsService::containerStatUpdated,
            this, &DashboardViewModel::onStatUpdated);
    connect(m_stats, &StatsService::diskUsageUpdated,
            this, &DashboardViewModel::onDiskUsageUpdated);

    m_refreshTimer.setInterval(3000);
    connect(&m_refreshTimer, &QTimer::timeout, this, &DashboardViewModel::refreshNow);
    m_refreshTimer.start();

    QTimer::singleShot(150, this, &DashboardViewModel::refreshNow);
}

void DashboardViewModel::setAutoRefresh(bool enabled)
{
    if (m_autoRefresh == enabled) {
        return;
    }
    m_autoRefresh = enabled;
    if (m_autoRefresh) {
        m_refreshTimer.start();
    } else {
        m_refreshTimer.stop();
    }
    emit autoRefreshChanged();
}

void DashboardViewModel::refreshNow()
{
    m_containers->fetchContainers();
    m_stats->fetchSystemDiskUsage();
}

QString DashboardViewModel::memoryText() const
{
    const QString used = ContainerListModel::formatBytes(m_usedMemoryBytes);
    if (m_engineInfo.memoryTotalBytes > 0) {
        return QStringLiteral("%1 / %2").arg(used, ContainerListModel::formatBytes(m_engineInfo.memoryTotalBytes));
    }
    return used;
}

QString DashboardViewModel::diskUsageText() const
{
    return ContainerListModel::formatBytes(m_diskUsageBytes);
}

QString DashboardViewModel::diskReclaimableText() const
{
    return ContainerListModel::formatBytes(m_diskReclaimableBytes);
}

void DashboardViewModel::onEngineInfoUpdated(const Docker::EngineInfo &info)
{
    m_engineInfo = info;
    emit updated();
}

void DashboardViewModel::onContainersUpdated(const QVector<Docker::ContainerSummary> &list)
{
    m_containerList = list;
    m_totalContainers = list.size();
    m_runningContainers = 0;
    m_pausedContainers = 0;
    m_stoppedContainers = 0;

    QStringList runningIds;
    for (auto &c : m_containerList) {
        const auto sample = m_stats->sampleFor(c.id);
        c.cpuPercent = sample.cpuPercent;
        c.memUsageBytes = sample.memUsageBytes;
        c.memLimitBytes = sample.memLimitBytes;

        if (c.state == QStringLiteral("running")) {
            ++m_runningContainers;
            runningIds.append(c.id);
        } else if (c.state == QStringLiteral("paused")) {
            ++m_pausedContainers;
        } else {
            ++m_stoppedContainers;
        }
    }

    if (!runningIds.isEmpty()) {
        m_stats->pollContainerStats(runningIds);
    }

    m_lastUpdatedText = QDateTime::currentDateTime().toString(QStringLiteral("HH:mm:ss"));
    recomputeAggregates();
}

void DashboardViewModel::onStatUpdated(const QString &id, double cpuPct, qint64 memUsage, qint64 memLimit)
{
    for (auto &c : m_containerList) {
        if (c.id == id) {
            c.cpuPercent = cpuPct;
            c.memUsageBytes = memUsage;
            c.memLimitBytes = memLimit;
            break;
        }
    }
    recomputeAggregates();
}

void DashboardViewModel::onDiskUsageUpdated(qint64 totalBytes, qint64 reclaimableBytes, int volumesCount, int networksCount)
{
    m_diskUsageBytes = totalBytes;
    m_diskReclaimableBytes = reclaimableBytes;
    m_totalVolumes = volumesCount;
    m_totalNetworks = networksCount;
    emit updated();
}

void DashboardViewModel::recomputeAggregates()
{
    double cpuSum = 0.0;
    qint64 memSum = 0;
    QVector<Docker::ContainerSummary> running;

    for (const auto &c : m_containerList) {
        if (c.state == QStringLiteral("running")) {
            cpuSum += c.cpuPercent;
            memSum += c.memUsageBytes;
            running.append(c);
        }
    }

    m_totalCpuPercent = cpuSum;
    m_usedMemoryBytes = memSum;

    std::sort(running.begin(), running.end(), [](const Docker::ContainerSummary &a, const Docker::ContainerSummary &b) {
        if (!qFuzzyCompare(a.cpuPercent, b.cpuPercent)) {
            return a.cpuPercent > b.cpuPercent;
        }
        return a.memUsageBytes > b.memUsageBytes;
    });

    m_topContainers.clear();
    const int limit = qMin(5, running.size());
    for (int i = 0; i < limit; ++i) {
        const auto &c = running.at(i);
        QVariantMap row;
        row.insert(QStringLiteral("id"), c.id);
        row.insert(QStringLiteral("name"), c.name);
        row.insert(QStringLiteral("image"), c.image);
        row.insert(QStringLiteral("cpuPercent"), c.cpuPercent);
        row.insert(QStringLiteral("memText"), ContainerListModel::formatBytes(c.memUsageBytes));
        m_topContainers.append(row);
    }

    emit updated();
}
