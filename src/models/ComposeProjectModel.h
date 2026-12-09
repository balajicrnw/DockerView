#pragma once

#include "services/ComposeService.h"
#include "services/ContainerService.h"

#include <QAbstractListModel>
#include <QVector>

class ComposeProjectModel : public QAbstractListModel
{
    Q_OBJECT
    Q_PROPERTY(int count READ rowCount NOTIFY countChanged)
    Q_PROPERTY(bool loading READ loading NOTIFY loadingChanged)

public:
    enum Roles {
        NameRole = Qt::UserRole + 1,
        WorkingDirRole,
        ConfigFilesRole,
        TotalCountRole,
        RunningCountRole,
        ContainersRole,
        BusyRole
    };

    explicit ComposeProjectModel(ComposeService *composeService,
                                 ContainerService *containerService,
                                 QObject *parent = nullptr);

    int rowCount(const QModelIndex &parent = QModelIndex()) const override;
    QVariant data(const QModelIndex &index, int role = Qt::DisplayRole) const override;
    QHash<int, QByteArray> roleNames() const override;
    bool loading() const { return m_containers ? m_containers->isFetching() : false; }

    Q_INVOKABLE void refresh();
    Q_INVOKABLE void upProject(const QString &name, const QString &configFiles, const QString &workingDir, const QString &profiles = QString());
    Q_INVOKABLE void startProject(const QString &name, const QString &configFiles, const QString &workingDir, const QString &profiles = QString());
    Q_INVOKABLE void stopProject(const QString &name, const QString &configFiles, const QString &workingDir, const QString &profiles = QString());
    Q_INVOKABLE void restartProject(const QString &name, const QString &configFiles, const QString &workingDir, const QString &profiles = QString());
    Q_INVOKABLE void viewProjectLogs(const QString &name, const QString &configFiles, const QString &workingDir, const QString &profiles = QString());
    Q_INVOKABLE void viewProjectConfig(const QString &name, const QString &configFiles, const QString &workingDir, const QString &profiles = QString());

signals:
    void countChanged();
    void loadingChanged();
    void outputReady(const QString &title, const QString &content);

private slots:
    void onProjectsUpdated(const QVector<ComposeProject> &projects);

private:
    ComposeService *m_compose = nullptr;
    ContainerService *m_containers = nullptr;
    QVector<ComposeProject> m_projects;
};
