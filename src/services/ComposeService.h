#pragma once

#include "app/NotificationManager.h"
#include "docker/DockerTypes.h"

#include <QObject>
#include <QSet>
#include <QVariantList>
#include <QVector>
#include <functional>

struct ComposeProject {
    QString name;
    QString workingDir;
    QString configFiles;
    int totalCount = 0;
    int runningCount = 0;
    QVariantList containers; // list of {id, name, service, state, status}
};

class ComposeService : public QObject
{
    Q_OBJECT
public:
    explicit ComposeService(NotificationManager *notifications, QObject *parent = nullptr);

    void updateFromContainers(const QVector<Docker::ContainerSummary> &containers);
    bool isProjectBusy(const QString &projectName) const { return m_busyProjects.contains(projectName); }
    void runComposeAction(const QString &projectName,
                          const QString &configFiles,
                          const QString &workingDir,
                          const QString &action,
                          const QString &profiles = QString());
    void fetchProjectOutput(const QString &projectName,
                            const QString &configFiles,
                            const QString &workingDir,
                            const QStringList &subArgs,
                            std::function<void(const QString &output, const QString &error)> callback,
                            const QString &profiles = QString());

signals:
    void projectsUpdated(const QVector<ComposeProject> &projects);
    void actionCompleted();
    void projectBusyChanged(const QString &projectName, bool busy);

private:
    QStringList buildBaseArgs(const QString &projectName,
                              const QString &configFiles,
                              const QString &profiles = QString()) const;

    NotificationManager *m_notifications = nullptr;
    QSet<QString> m_busyProjects;
};
