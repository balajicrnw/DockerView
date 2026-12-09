#pragma once

#include "docker/DockerTypes.h"
#include "services/ContainerService.h"
#include "services/StatsService.h"
#include "services/SystemHealthService.h"

#include <QObject>
#include <QTimer>
#include <QVariantList>

class DashboardViewModel : public QObject
{
    Q_OBJECT
    Q_PROPERTY(int totalContainers READ totalContainers NOTIFY updated)
    Q_PROPERTY(int runningContainers READ runningContainers NOTIFY updated)
    Q_PROPERTY(int stoppedContainers READ stoppedContainers NOTIFY updated)
    Q_PROPERTY(int pausedContainers READ pausedContainers NOTIFY updated)
    Q_PROPERTY(int totalImages READ totalImages NOTIFY updated)
    Q_PROPERTY(int totalVolumes READ totalVolumes NOTIFY updated)
    Q_PROPERTY(int totalNetworks READ totalNetworks NOTIFY updated)

    Q_PROPERTY(bool engineConnected READ engineConnected NOTIFY updated)
    Q_PROPERTY(QString engineVersion READ engineVersion NOTIFY updated)
    Q_PROPERTY(QString osName READ osName NOTIFY updated)
    Q_PROPERTY(QString architecture READ architecture NOTIFY updated)
    Q_PROPERTY(int cpuCount READ cpuCount NOTIFY updated)

    Q_PROPERTY(double totalCpuPercent READ totalCpuPercent NOTIFY updated)
    Q_PROPERTY(qint64 usedMemoryBytes READ usedMemoryBytes NOTIFY updated)
    Q_PROPERTY(qint64 totalMemoryBytes READ totalMemoryBytes NOTIFY updated)
    Q_PROPERTY(QString memoryText READ memoryText NOTIFY updated)
    Q_PROPERTY(QString diskUsageText READ diskUsageText NOTIFY updated)
    Q_PROPERTY(QString diskReclaimableText READ diskReclaimableText NOTIFY updated)

    Q_PROPERTY(QVariantList topContainers READ topContainers NOTIFY updated)
    Q_PROPERTY(bool autoRefresh READ autoRefresh WRITE setAutoRefresh NOTIFY autoRefreshChanged)
    Q_PROPERTY(QString lastUpdatedText READ lastUpdatedText NOTIFY updated)
    Q_PROPERTY(bool loading READ loading NOTIFY loadingChanged)

public:
    explicit DashboardViewModel(SystemHealthService *health,
                                ContainerService *containers,
                                StatsService *stats,
                                QObject *parent = nullptr);

    int totalContainers() const { return m_totalContainers; }
    int runningContainers() const { return m_runningContainers; }
    int stoppedContainers() const { return m_stoppedContainers; }
    int pausedContainers() const { return m_pausedContainers; }
    int totalImages() const { return m_engineInfo.imagesCount; }
    int totalVolumes() const { return m_totalVolumes; }
    int totalNetworks() const { return m_totalNetworks; }

    bool engineConnected() const { return m_engineInfo.connected; }
    QString engineVersion() const { return m_engineInfo.version; }
    QString osName() const { return m_engineInfo.os; }
    QString architecture() const { return m_engineInfo.architecture; }
    int cpuCount() const { return m_engineInfo.cpuCount; }

    double totalCpuPercent() const { return m_totalCpuPercent; }
    qint64 usedMemoryBytes() const { return m_usedMemoryBytes; }
    qint64 totalMemoryBytes() const { return m_engineInfo.memoryTotalBytes; }
    QString memoryText() const;
    QString diskUsageText() const;
    QString diskReclaimableText() const;

    QVariantList topContainers() const { return m_topContainers; }
    bool autoRefresh() const { return m_autoRefresh; }
    void setAutoRefresh(bool enabled);
    QString lastUpdatedText() const { return m_lastUpdatedText; }
    bool loading() const { return m_containers ? m_containers->isFetching() : false; }

    Q_INVOKABLE void refreshNow();

signals:
    void updated();
    void autoRefreshChanged();
    void loadingChanged();

private slots:
    void onEngineInfoUpdated(const Docker::EngineInfo &info);
    void onContainersUpdated(const QVector<Docker::ContainerSummary> &list);
    void onStatUpdated(const QString &id, double cpuPct, qint64 memUsage, qint64 memLimit);
    void onDiskUsageUpdated(qint64 totalBytes, qint64 reclaimableBytes, int volumesCount, int networksCount);

private:
    void recomputeAggregates();

    SystemHealthService *m_health = nullptr;
    ContainerService *m_containers = nullptr;
    StatsService *m_stats = nullptr;

    Docker::EngineInfo m_engineInfo;
    QVector<Docker::ContainerSummary> m_containerList;

    int m_totalContainers = 0;
    int m_runningContainers = 0;
    int m_stoppedContainers = 0;
    int m_pausedContainers = 0;
    int m_totalVolumes = 0;
    int m_totalNetworks = 0;

    double m_totalCpuPercent = 0.0;
    qint64 m_usedMemoryBytes = 0;
    qint64 m_diskUsageBytes = 0;
    qint64 m_diskReclaimableBytes = 0;

    QVariantList m_topContainers;
    bool m_autoRefresh = true;
    QString m_lastUpdatedText;
    QTimer m_refreshTimer;
};
