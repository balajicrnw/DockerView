#pragma once

#include "docker/DockerTypes.h"
#include "services/ContainerService.h"
#include "services/StatsService.h"

#include <QAbstractListModel>
#include <QSet>
#include <QStringList>
#include <QVector>

class ContainerListModel : public QAbstractListModel
{
    Q_OBJECT
    Q_PROPERTY(QString searchQuery READ searchQuery WRITE setSearchQuery NOTIFY filterChanged)
    Q_PROPERTY(QString statusFilter READ statusFilter WRITE setStatusFilter NOTIFY filterChanged)
    Q_PROPERTY(QString sortKey READ sortKey NOTIFY sortChanged)
    Q_PROPERTY(bool sortAscending READ sortAscending NOTIFY sortChanged)
    Q_PROPERTY(int count READ rowCount NOTIFY countChanged)
    Q_PROPERTY(int totalCount READ totalCount NOTIFY countChanged)
    Q_PROPERTY(int selectedCount READ selectedCount NOTIFY selectionChanged)
    Q_PROPERTY(bool loading READ loading NOTIFY loadingChanged)
    Q_PROPERTY(QString lastError READ lastError NOTIFY errorChanged)

public:
    enum Roles {
        IdRole = Qt::UserRole + 1,
        ShortIdRole,
        NameRole,
        ImageRole,
        StateRole,
        StatusRole,
        CreatedRole,
        CreatedTextRole,
        PortsTextRole,
        CpuPercentRole,
        MemUsageBytesRole,
        MemLimitBytesRole,
        MemTextRole,
        ComposeProjectRole,
        SelectedRole,
        BusyRole,
        PendingActionRole
    };

    explicit ContainerListModel(ContainerService *service,
                                StatsService *statsService,
                                QObject *parent = nullptr);

    int rowCount(const QModelIndex &parent = QModelIndex()) const override;
    QVariant data(const QModelIndex &index, int role = Qt::DisplayRole) const override;
    QHash<int, QByteArray> roleNames() const override;

    QString searchQuery() const { return m_searchQuery; }
    void setSearchQuery(const QString &query);

    QString statusFilter() const { return m_statusFilter; }
    void setStatusFilter(const QString &filter);

    QString sortKey() const { return m_sortKey; }
    bool sortAscending() const { return m_sortAscending; }

    int totalCount() const { return m_allContainers.size(); }
    int selectedCount() const { return m_selectedIds.size(); }
    bool loading() const { return m_service ? m_service->isFetching() : false; }
    QString lastError() const { return m_lastError; }

    Q_INVOKABLE void clearError();

    Q_INVOKABLE void refresh();
    Q_INVOKABLE void sortBy(const QString &key);
    Q_INVOKABLE void toggleSelect(const QString &id);
    Q_INVOKABLE void selectAllVisible(bool select);
    Q_INVOKABLE void clearSelection();
    Q_INVOKABLE QStringList selectedIds() const;

    // Container actions (wired for Phase 5 as well)
    Q_INVOKABLE void startContainer(const QString &id, const QString &name);
    Q_INVOKABLE void stopContainer(const QString &id, const QString &name);
    Q_INVOKABLE void restartContainer(const QString &id, const QString &name);
    Q_INVOKABLE void pauseContainer(const QString &id, const QString &name);
    Q_INVOKABLE void unpauseContainer(const QString &id, const QString &name);
    Q_INVOKABLE void removeContainer(const QString &id, const QString &name);
    Q_INVOKABLE void inspectContainer(const QString &id, const QString &name);
    Q_INVOKABLE void runBulkAction(const QString &action);

    Q_INVOKABLE QVariantList runningContainersList() const;

    static QString formatBytes(qint64 bytes);

signals:
    void filterChanged();
    void sortChanged();
    void countChanged();
    void selectionChanged();
    void loadingChanged();
    void errorChanged();
    void inspectReady(const QString &title, const QString &jsonText);

private slots:
    void onContainersUpdated(const QVector<Docker::ContainerSummary> &containers);
    void onContainerStatUpdated(const QString &id, double cpuPct, qint64 memUsage, qint64 memLimit);
    void onContainerBusyChanged(const QString &id, bool busy, const QString &actionLabel);

private:
    void rebuildFiltered();

    ContainerService *m_service = nullptr;
    StatsService *m_statsService = nullptr;
    QVector<Docker::ContainerSummary> m_allContainers;
    QVector<Docker::ContainerSummary> m_visibleContainers;
    QSet<QString> m_selectedIds;
    QString m_searchQuery;
    QString m_statusFilter = QStringLiteral("all");
    QString m_sortKey = QStringLiteral("name");
    bool m_sortAscending = true;
    QString m_lastError;
};
