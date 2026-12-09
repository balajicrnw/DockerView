#include "NetworkListModel.h"

#include <QTimer>
#include <algorithm>

NetworkListModel::NetworkListModel(NetworkService *service, QObject *parent)
    : QAbstractListModel(parent)
    , m_service(service)
{
    connect(m_service, &NetworkService::networksUpdated, this, &NetworkListModel::onNetworksUpdated);
    connect(m_service, &NetworkService::loadingChanged, this, &NetworkListModel::loadingChanged);
    QTimer::singleShot(350, this, &NetworkListModel::refresh);
}

int NetworkListModel::rowCount(const QModelIndex &parent) const
{
    return parent.isValid() ? 0 : m_visibleNetworks.size();
}

QVariant NetworkListModel::data(const QModelIndex &index, int role) const
{
    if (!index.isValid() || index.row() < 0 || index.row() >= m_visibleNetworks.size()) {
        return {};
    }
    const auto &n = m_visibleNetworks.at(index.row());
    switch (role) {
    case IdRole: return n.id;
    case ShortIdRole: return n.shortId;
    case NameRole: return n.name;
    case DriverRole: return n.driver;
    case ScopeRole: return n.scope;
    case ContainersTextRole:
        return n.connectedContainers.isEmpty()
                   ? QStringLiteral("None")
                   : n.connectedContainers.join(QStringLiteral(", "));
    case ContainersCountRole: return n.connectedContainers.size();
    default: return {};
    }
}

QHash<int, QByteArray> NetworkListModel::roleNames() const
{
    return {
        {IdRole, "networkId"},
        {ShortIdRole, "shortId"},
        {NameRole, "name"},
        {DriverRole, "driver"},
        {ScopeRole, "scope"},
        {ContainersTextRole, "containersText"},
        {ContainersCountRole, "containersCount"}
    };
}

void NetworkListModel::setSearchQuery(const QString &q)
{
    if (m_searchQuery == q) return;
    m_searchQuery = q;
    emit filterChanged();
    rebuildFiltered();
}

void NetworkListModel::refresh()
{
    m_service->fetchNetworks();
}

void NetworkListModel::inspectNetwork(const QString &id, const QString &name)
{
    m_service->inspectNetwork(id, [this, name](const QString &text, const QString &err) {
        emit inspectReady(QStringLiteral("Inspect Network: %1").arg(name), err.isEmpty() ? text : err);
    });
}

void NetworkListModel::createNetwork(const QString &name, const QString &driver)
{
    m_service->createNetwork(name, driver);
}

void NetworkListModel::removeNetwork(const QString &id, const QString &name)
{
    m_service->removeNetwork(id, name);
}

void NetworkListModel::onNetworksUpdated(const QVector<Docker::NetworkSummary> &networks)
{
    m_allNetworks = networks;
    rebuildFiltered();
}

void NetworkListModel::rebuildFiltered()
{
    QVector<Docker::NetworkSummary> filtered;
    const QString q = m_searchQuery.trimmed().toLower();
    for (const auto &n : m_allNetworks) {
        if (!q.isEmpty() && !n.name.toLower().contains(q) && !n.driver.toLower().contains(q) && !n.shortId.toLower().contains(q)) {
            continue;
        }
        filtered.append(n);
    }
    std::sort(filtered.begin(), filtered.end(), [](const Docker::NetworkSummary &a, const Docker::NetworkSummary &b) {
        return a.name.compare(b.name, Qt::CaseInsensitive) < 0;
    });
    beginResetModel();
    m_visibleNetworks = std::move(filtered);
    endResetModel();
    emit countChanged();
}
