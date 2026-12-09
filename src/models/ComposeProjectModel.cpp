#include "ComposeProjectModel.h"

ComposeProjectModel::ComposeProjectModel(ComposeService *composeService,
                                         ContainerService *containerService,
                                         QObject *parent)
    : QAbstractListModel(parent)
    , m_compose(composeService)
    , m_containers(containerService)
{
    connect(m_containers, &ContainerService::containersUpdated,
            m_compose, &ComposeService::updateFromContainers);
    connect(m_containers, &ContainerService::loadingChanged,
            this, &ComposeProjectModel::loadingChanged);
    connect(m_compose, &ComposeService::projectsUpdated,
            this, &ComposeProjectModel::onProjectsUpdated);
    connect(m_compose, &ComposeService::actionCompleted,
            this, &ComposeProjectModel::refresh);
    connect(m_compose, &ComposeService::projectBusyChanged,
            this, [this](const QString &projectName, bool) {
        for (int i = 0; i < m_projects.size(); ++i) {
            if (m_projects.at(i).name == projectName) {
                const QModelIndex idx = index(i);
                emit dataChanged(idx, idx, {BusyRole});
                break;
            }
        }
    });
}

int ComposeProjectModel::rowCount(const QModelIndex &parent) const
{
    return parent.isValid() ? 0 : m_projects.size();
}

QVariant ComposeProjectModel::data(const QModelIndex &index, int role) const
{
    if (!index.isValid() || index.row() < 0 || index.row() >= m_projects.size()) {
        return {};
    }
    const auto &p = m_projects.at(index.row());
    switch (role) {
    case NameRole: return p.name;
    case WorkingDirRole: return p.workingDir;
    case ConfigFilesRole: return p.configFiles;
    case TotalCountRole: return p.totalCount;
    case RunningCountRole: return p.runningCount;
    case ContainersRole: return p.containers;
    case BusyRole: return m_compose ? m_compose->isProjectBusy(p.name) : false;
    default: return {};
    }
}

QHash<int, QByteArray> ComposeProjectModel::roleNames() const
{
    return {
        {NameRole, "name"},
        {WorkingDirRole, "workingDir"},
        {ConfigFilesRole, "configFiles"},
        {TotalCountRole, "totalCount"},
        {RunningCountRole, "runningCount"},
        {ContainersRole, "containers"},
        {BusyRole, "busy"}
    };
}

void ComposeProjectModel::refresh()
{
    m_containers->fetchContainers();
}

void ComposeProjectModel::upProject(const QString &name, const QString &configFiles, const QString &workingDir, const QString &profiles)
{
    m_compose->runComposeAction(name, configFiles, workingDir, QStringLiteral("up"), profiles);
}

void ComposeProjectModel::startProject(const QString &name, const QString &configFiles, const QString &workingDir, const QString &profiles)
{
    m_compose->runComposeAction(name, configFiles, workingDir, QStringLiteral("start"), profiles);
}

void ComposeProjectModel::stopProject(const QString &name, const QString &configFiles, const QString &workingDir, const QString &profiles)
{
    m_compose->runComposeAction(name, configFiles, workingDir, QStringLiteral("stop"), profiles);
}

void ComposeProjectModel::restartProject(const QString &name, const QString &configFiles, const QString &workingDir, const QString &profiles)
{
    m_compose->runComposeAction(name, configFiles, workingDir, QStringLiteral("restart"), profiles);
}

void ComposeProjectModel::viewProjectLogs(const QString &name, const QString &configFiles, const QString &workingDir, const QString &profiles)
{
    m_compose->fetchProjectOutput(name, configFiles, workingDir,
                                  {QStringLiteral("logs"), QStringLiteral("--no-color"), QStringLiteral("--tail"), QStringLiteral("200")},
                                  [this, name](const QString &out, const QString &err) {
        emit outputReady(QStringLiteral("Compose Logs: %1").arg(name), err.isEmpty() ? out : (out + QStringLiteral("\n") + err));
    }, profiles);
}

void ComposeProjectModel::viewProjectConfig(const QString &name, const QString &configFiles, const QString &workingDir, const QString &profiles)
{
    m_compose->fetchProjectOutput(name, configFiles, workingDir,
                                  {QStringLiteral("config")},
                                  [this, name](const QString &out, const QString &err) {
        emit outputReady(QStringLiteral("Compose Config: %1").arg(name), err.isEmpty() ? out : err);
    }, profiles);
}

void ComposeProjectModel::onProjectsUpdated(const QVector<ComposeProject> &projects)
{
    beginResetModel();
    m_projects = projects;
    endResetModel();
    emit countChanged();
}
