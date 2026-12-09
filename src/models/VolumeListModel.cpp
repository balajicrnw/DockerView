#include "VolumeListModel.h"

#include <QTimer>
#include <algorithm>

VolumeListModel::VolumeListModel(VolumeService *service, QObject *parent)
    : QAbstractListModel(parent)
    , m_service(service)
{
    connect(m_service, &VolumeService::volumesUpdated, this, &VolumeListModel::onVolumesUpdated);
    connect(m_service, &VolumeService::loadingChanged, this, &VolumeListModel::loadingChanged);
    QTimer::singleShot(300, this, &VolumeListModel::refresh);
}

int VolumeListModel::rowCount(const QModelIndex &parent) const
{
    return parent.isValid() ? 0 : m_visibleVolumes.size();
}

QVariant VolumeListModel::data(const QModelIndex &index, int role) const
{
    if (!index.isValid() || index.row() < 0 || index.row() >= m_visibleVolumes.size()) {
        return {};
    }
    const auto &v = m_visibleVolumes.at(index.row());
    switch (role) {
    case NameRole: return v.name;
    case DriverRole: return v.driver;
    case MountpointRole: return v.mountpoint;
    case ScopeRole: return v.scope;
    case CreatedAtRole: return v.createdAt;
    case InUseRole: return v.inUse;
    default: return {};
    }
}

QHash<int, QByteArray> VolumeListModel::roleNames() const
{
    return {
        {NameRole, "name"},
        {DriverRole, "driver"},
        {MountpointRole, "mountpoint"},
        {ScopeRole, "scope"},
        {CreatedAtRole, "createdAt"},
        {InUseRole, "inUse"}
    };
}

void VolumeListModel::setSearchQuery(const QString &q)
{
    if (m_searchQuery == q) return;
    m_searchQuery = q;
    emit filterChanged();
    rebuildFiltered();
}

void VolumeListModel::refresh()
{
    m_service->fetchVolumes();
}

void VolumeListModel::inspectVolume(const QString &name)
{
    m_service->inspectVolume(name, [this, name](const QString &text, const QString &err) {
        emit inspectReady(QStringLiteral("Inspect Volume: %1").arg(name), err.isEmpty() ? text : err);
    });
}

void VolumeListModel::removeVolume(const QString &name)
{
    m_service->removeVolume(name);
}

void VolumeListModel::pruneUnused()
{
    m_service->pruneUnusedVolumes();
}

void VolumeListModel::onVolumesUpdated(const QVector<Docker::VolumeSummary> &volumes)
{
    m_allVolumes = volumes;
    rebuildFiltered();
}

void VolumeListModel::rebuildFiltered()
{
    QVector<Docker::VolumeSummary> filtered;
    const QString q = m_searchQuery.trimmed().toLower();
    for (const auto &v : m_allVolumes) {
        if (!q.isEmpty() && !v.name.toLower().contains(q) && !v.mountpoint.toLower().contains(q)) {
            continue;
        }
        filtered.append(v);
    }
    std::sort(filtered.begin(), filtered.end(), [](const Docker::VolumeSummary &a, const Docker::VolumeSummary &b) {
        return a.name.compare(b.name, Qt::CaseInsensitive) < 0;
    });
    beginResetModel();
    m_visibleVolumes = std::move(filtered);
    endResetModel();
    emit countChanged();
}
