#pragma once

#include "docker/DockerTypes.h"
#include "services/NetworkService.h"

#include <QAbstractListModel>
#include <QVector>

class NetworkListModel : public QAbstractListModel
{
    Q_OBJECT
    Q_PROPERTY(QString searchQuery READ searchQuery WRITE setSearchQuery NOTIFY filterChanged)
    Q_PROPERTY(int count READ rowCount NOTIFY countChanged)
    Q_PROPERTY(int totalCount READ totalCount NOTIFY countChanged)
    Q_PROPERTY(bool loading READ loading NOTIFY loadingChanged)

public:
    enum Roles {
        IdRole = Qt::UserRole + 1,
        ShortIdRole,
        NameRole,
        DriverRole,
        ScopeRole,
        ContainersTextRole,
        ContainersCountRole
    };

    explicit NetworkListModel(NetworkService *service, QObject *parent = nullptr);

    int rowCount(const QModelIndex &parent = QModelIndex()) const override;
    QVariant data(const QModelIndex &index, int role = Qt::DisplayRole) const override;
    QHash<int, QByteArray> roleNames() const override;

    QString searchQuery() const { return m_searchQuery; }
    void setSearchQuery(const QString &q);
    int totalCount() const { return m_allNetworks.size(); }
    bool loading() const { return m_service ? m_service->isFetching() : false; }

    Q_INVOKABLE void refresh();
    Q_INVOKABLE void inspectNetwork(const QString &id, const QString &name);
    Q_INVOKABLE void createNetwork(const QString &name, const QString &driver);
    Q_INVOKABLE void removeNetwork(const QString &id, const QString &name);

signals:
    void filterChanged();
    void countChanged();
    void loadingChanged();
    void inspectReady(const QString &title, const QString &jsonText);

private slots:
    void onNetworksUpdated(const QVector<Docker::NetworkSummary> &networks);

private:
    void rebuildFiltered();

    NetworkService *m_service = nullptr;
    QVector<Docker::NetworkSummary> m_allNetworks;
    QVector<Docker::NetworkSummary> m_visibleNetworks;
    QString m_searchQuery;
};
