#include "ContainerListModel.h"

#include <QDateTime>
#include <algorithm>

ContainerListModel::ContainerListModel(ContainerService *service,
                                       StatsService *statsService,
                                       QObject *parent)
    : QAbstractListModel(parent)
    , m_service(service)
    , m_statsService(statsService)
{
    connect(m_service, &ContainerService::containersUpdated,
            this, &ContainerListModel::onContainersUpdated);
    connect(m_service, &ContainerService::actionCompleted,
            this, &ContainerListModel::refresh);
    connect(m_service, &ContainerService::containerBusyChanged,
            this, &ContainerListModel::onContainerBusyChanged);
    connect(m_service, &ContainerService::loadingChanged,
            this, &ContainerListModel::loadingChanged);
    connect(m_service, &ContainerService::actionError,
            this, [this](const QString &name, const QString &err) {
        m_lastError = QStringLiteral("%1: %2").arg(name, err);
        emit errorChanged();
    });
    if (m_statsService) {
        connect(m_statsService, &StatsService::containerStatUpdated,
                this, &ContainerListModel::onContainerStatUpdated);
    }
}

int ContainerListModel::rowCount(const QModelIndex &parent) const
{
    return parent.isValid() ? 0 : m_visibleContainers.size();
}

QVariant ContainerListModel::data(const QModelIndex &index, int role) const
{
    if (!index.isValid() || index.row() < 0 || index.row() >= m_visibleContainers.size()) {
        return {};
    }
    const Docker::ContainerSummary &c = m_visibleContainers.at(index.row());
    switch (role) {
    case IdRole: return c.id;
    case ShortIdRole: return c.shortId;
    case NameRole: return c.name;
    case ImageRole: return c.image;
    case StateRole: return c.state;
    case StatusRole: return c.status;
    case CreatedRole: return c.created;
    case CreatedTextRole:
        return c.created > 0
                   ? QDateTime::fromSecsSinceEpoch(c.created).toString(QStringLiteral("yyyy-MM-dd HH:mm"))
                   : QStringLiteral("-");
    case PortsTextRole: return c.portsText.isEmpty() ? QStringLiteral("-") : c.portsText;
    case CpuPercentRole: return c.cpuPercent;
    case MemUsageBytesRole: return c.memUsageBytes;
    case MemLimitBytesRole: return c.memLimitBytes;
    case MemTextRole:
        return c.state == QStringLiteral("running") && c.memUsageBytes > 0
                   ? formatBytes(c.memUsageBytes)
                   : QStringLiteral("-");
    case ComposeProjectRole: return c.composeProject;
    case SelectedRole: return m_selectedIds.contains(c.id);
    case BusyRole: return m_service ? m_service->isContainerBusy(c.id) : false;
    case PendingActionRole: return m_service ? m_service->pendingActionFor(c.id) : QString();
    default: return {};
    }
}

QHash<int, QByteArray> ContainerListModel::roleNames() const
{
    return {
        {IdRole, "containerId"},
        {ShortIdRole, "shortId"},
        {NameRole, "name"},
        {ImageRole, "image"},
        {StateRole, "state"},
        {StatusRole, "status"},
        {CreatedRole, "created"},
        {CreatedTextRole, "createdText"},
        {PortsTextRole, "portsText"},
        {CpuPercentRole, "cpuPercent"},
        {MemUsageBytesRole, "memUsageBytes"},
        {MemLimitBytesRole, "memLimitBytes"},
        {MemTextRole, "memText"},
        {ComposeProjectRole, "composeProject"},
        {SelectedRole, "selected"},
        {BusyRole, "busy"},
        {PendingActionRole, "pendingAction"}
    };
}

QString ContainerListModel::formatBytes(qint64 bytes)
{
    if (bytes <= 0) {
        return QStringLiteral("0 B");
    }
    const double b = static_cast<double>(bytes);
    if (b < 1024.0) return QStringLiteral("%1 B").arg(bytes);
    if (b < 1024.0 * 1024.0) return QStringLiteral("%1 KB").arg(b / 1024.0, 0, 'f', 1);
    if (b < 1024.0 * 1024.0 * 1024.0) return QStringLiteral("%1 MB").arg(b / (1024.0 * 1024.0), 0, 'f', 1);
    return QStringLiteral("%1 GB").arg(b / (1024.0 * 1024.0 * 1024.0), 0, 'f', 2);
}

void ContainerListModel::setSearchQuery(const QString &query)
{
    if (m_searchQuery == query) {
        return;
    }
    m_searchQuery = query;
    emit filterChanged();
    rebuildFiltered();
}

void ContainerListModel::setStatusFilter(const QString &filter)
{
    if (m_statusFilter == filter) {
        return;
    }
    m_statusFilter = filter;
    emit filterChanged();
    rebuildFiltered();
}

void ContainerListModel::sortBy(const QString &key)
{
    if (m_sortKey == key) {
        m_sortAscending = !m_sortAscending;
    } else {
        m_sortKey = key;
        m_sortAscending = true;
    }
    emit sortChanged();
    rebuildFiltered();
}

void ContainerListModel::refresh()
{
    m_service->fetchContainers();
}

void ContainerListModel::toggleSelect(const QString &id)
{
    if (m_selectedIds.contains(id)) {
        m_selectedIds.remove(id);
    } else {
        m_selectedIds.insert(id);
    }
    emit selectionChanged();
    for (int i = 0; i < m_visibleContainers.size(); ++i) {
        if (m_visibleContainers.at(i).id == id) {
            const QModelIndex idx = index(i);
            emit dataChanged(idx, idx, {SelectedRole});
            break;
        }
    }
}

void ContainerListModel::selectAllVisible(bool select)
{
    if (select) {
        for (const auto &c : m_visibleContainers) {
            m_selectedIds.insert(c.id);
        }
    } else {
        m_selectedIds.clear();
    }
    emit selectionChanged();
    if (!m_visibleContainers.isEmpty()) {
        emit dataChanged(index(0), index(m_visibleContainers.size() - 1), {SelectedRole});
    }
}

void ContainerListModel::clearSelection()
{
    selectAllVisible(false);
}

QStringList ContainerListModel::selectedIds() const
{
    return m_selectedIds.values();
}

void ContainerListModel::startContainer(const QString &id, const QString &name)
{
    m_service->startContainer(id, name);
}

void ContainerListModel::stopContainer(const QString &id, const QString &name)
{
    m_service->stopContainer(id, name);
}

void ContainerListModel::restartContainer(const QString &id, const QString &name)
{
    m_service->restartContainer(id, name);
}

void ContainerListModel::pauseContainer(const QString &id, const QString &name)
{
    m_service->pauseContainer(id, name);
}

void ContainerListModel::unpauseContainer(const QString &id, const QString &name)
{
    m_service->unpauseContainer(id, name);
}

void ContainerListModel::removeContainer(const QString &id, const QString &name)
{
    m_selectedIds.remove(id);
    emit selectionChanged();
    m_service->removeContainer(id, name, true);
}

void ContainerListModel::inspectContainer(const QString &id, const QString &name)
{
    m_service->inspectContainer(id, [this, name](const QString &prettyJson, const QString &err) {
        if (!err.isEmpty()) {
            emit inspectReady(QStringLiteral("Inspect: %1").arg(name), QStringLiteral("Error: %1").arg(err));
        } else {
            emit inspectReady(QStringLiteral("Inspect: %1").arg(name), prettyJson);
        }
    });
}

void ContainerListModel::runBulkAction(const QString &action)
{
    const QStringList ids = m_selectedIds.values();
    for (const QString &id : ids) {
        QString name = id.left(12);
        for (const auto &c : m_allContainers) {
            if (c.id == id) {
                name = c.name;
                break;
            }
        }
        if (action == QStringLiteral("start")) m_service->startContainer(id, name);
        else if (action == QStringLiteral("stop")) m_service->stopContainer(id, name);
        else if (action == QStringLiteral("restart")) m_service->restartContainer(id, name);
        else if (action == QStringLiteral("remove")) m_service->removeContainer(id, name, true);
    }
    if (action == QStringLiteral("remove")) {
        clearSelection();
    }
}

QVariantList ContainerListModel::runningContainersList() const
{
    QVariantList list;
    for (const auto &c : m_allContainers) {
        if (c.state == QStringLiteral("running")) {
            QVariantMap m;
            m.insert(QStringLiteral("id"), c.id);
            m.insert(QStringLiteral("name"), c.name);
            m.insert(QStringLiteral("image"), c.image);
            list.append(m);
        }
    }
    return list;
}

void ContainerListModel::clearError()
{
    if (!m_lastError.isEmpty()) {
        m_lastError.clear();
        emit errorChanged();
    }
}

void ContainerListModel::onContainerBusyChanged(const QString &id, bool, const QString &)
{
    for (int i = 0; i < m_visibleContainers.size(); ++i) {
        if (m_visibleContainers.at(i).id == id) {
            const QModelIndex idx = index(i);
            emit dataChanged(idx, idx, {BusyRole, PendingActionRole});
            break;
        }
    }
}

void ContainerListModel::onContainersUpdated(const QVector<Docker::ContainerSummary> &containers)
{
    m_allContainers = containers;
    if (m_statsService) {
        for (auto &c : m_allContainers) {
            const auto sample = m_statsService->sampleFor(c.id);
            c.cpuPercent = sample.cpuPercent;
            c.memUsageBytes = sample.memUsageBytes;
            c.memLimitBytes = sample.memLimitBytes;
        }
    }
    rebuildFiltered();
}

void ContainerListModel::onContainerStatUpdated(const QString &id, double cpuPct, qint64 memUsage, qint64 memLimit)
{
    for (auto &c : m_allContainers) {
        if (c.id == id) {
            c.cpuPercent = cpuPct;
            c.memUsageBytes = memUsage;
            c.memLimitBytes = memLimit;
            break;
        }
    }
    for (int i = 0; i < m_visibleContainers.size(); ++i) {
        if (m_visibleContainers.at(i).id == id) {
            m_visibleContainers[i].cpuPercent = cpuPct;
            m_visibleContainers[i].memUsageBytes = memUsage;
            m_visibleContainers[i].memLimitBytes = memLimit;
            const QModelIndex idx = index(i);
            emit dataChanged(idx, idx, {CpuPercentRole, MemUsageBytesRole, MemLimitBytesRole, MemTextRole});
            break;
        }
    }
}

void ContainerListModel::rebuildFiltered()
{
    QVector<Docker::ContainerSummary> filtered;
    const QString q = m_searchQuery.trimmed().toLower();

    for (const auto &c : m_allContainers) {
        if (m_statusFilter == QStringLiteral("running") && c.state != QStringLiteral("running")) {
            continue;
        }
        if (m_statusFilter == QStringLiteral("stopped") &&
            c.state != QStringLiteral("exited") && c.state != QStringLiteral("created") && c.state != QStringLiteral("dead")) {
            continue;
        }
        if (m_statusFilter == QStringLiteral("paused") && c.state != QStringLiteral("paused")) {
            continue;
        }

        if (!q.isEmpty()) {
            const bool match = c.name.toLower().contains(q)
                               || c.shortId.toLower().contains(q)
                               || c.image.toLower().contains(q)
                               || c.portsText.toLower().contains(q)
                               || c.composeProject.toLower().contains(q);
            if (!match) {
                continue;
            }
        }
        filtered.append(c);
    }

    std::sort(filtered.begin(), filtered.end(), [this](const Docker::ContainerSummary &a, const Docker::ContainerSummary &b) {
        int cmp = 0;
        if (m_sortKey == QStringLiteral("image")) {
            cmp = a.image.compare(b.image, Qt::CaseInsensitive);
        } else if (m_sortKey == QStringLiteral("state")) {
            cmp = a.state.compare(b.state, Qt::CaseInsensitive);
        } else if (m_sortKey == QStringLiteral("created")) {
            cmp = (a.created < b.created) ? -1 : (a.created > b.created ? 1 : 0);
        } else if (m_sortKey == QStringLiteral("cpu")) {
            cmp = (a.cpuPercent < b.cpuPercent) ? -1 : (a.cpuPercent > b.cpuPercent ? 1 : 0);
        } else if (m_sortKey == QStringLiteral("mem")) {
            cmp = (a.memUsageBytes < b.memUsageBytes) ? -1 : (a.memUsageBytes > b.memUsageBytes ? 1 : 0);
        } else {
            cmp = a.name.compare(b.name, Qt::CaseInsensitive);
        }
        return m_sortAscending ? (cmp < 0) : (cmp > 0);
    });

    beginResetModel();
    m_visibleContainers = std::move(filtered);
    endResetModel();
    emit countChanged();
}
