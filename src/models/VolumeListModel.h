#pragma once

#include "docker/DockerTypes.h"
#include "services/VolumeService.h"

#include <QAbstractListModel>
#include <QVector>

class VolumeListModel : public QAbstractListModel
{
    Q_OBJECT
    Q_PROPERTY(QString searchQuery READ searchQuery WRITE setSearchQuery NOTIFY filterChanged)
    Q_PROPERTY(int count READ rowCount NOTIFY countChanged)
    Q_PROPERTY(int totalCount READ totalCount NOTIFY countChanged)
    Q_PROPERTY(bool loading READ loading NOTIFY loadingChanged)

public:
    enum Roles {
        NameRole = Qt::UserRole + 1,
        DriverRole,
        MountpointRole,
        ScopeRole,
        CreatedAtRole,
        InUseRole
    };

    explicit VolumeListModel(VolumeService *service, QObject *parent = nullptr);

    int rowCount(const QModelIndex &parent = QModelIndex()) const override;
    QVariant data(const QModelIndex &index, int role = Qt::DisplayRole) const override;
    QHash<int, QByteArray> roleNames() const override;

    QString searchQuery() const { return m_searchQuery; }
    void setSearchQuery(const QString &q);
    int totalCount() const { return m_allVolumes.size(); }
    bool loading() const { return m_service ? m_service->isFetching() : false; }

    Q_INVOKABLE void refresh();
    Q_INVOKABLE void inspectVolume(const QString &name);
    Q_INVOKABLE void removeVolume(const QString &name);
    Q_INVOKABLE void pruneUnused();

signals:
    void filterChanged();
    void countChanged();
    void loadingChanged();
    void inspectReady(const QString &title, const QString &jsonText);

private slots:
    void onVolumesUpdated(const QVector<Docker::VolumeSummary> &volumes);

private:
    void rebuildFiltered();

    VolumeService *m_service = nullptr;
    QVector<Docker::VolumeSummary> m_allVolumes;
    QVector<Docker::VolumeSummary> m_visibleVolumes;
    QString m_searchQuery;
};
