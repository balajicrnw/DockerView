#include "ComposeService.h"

#include <QFile>
#include <QMap>
#include <QProcess>
#include <QRegularExpression>

ComposeService::ComposeService(NotificationManager *notifications, QObject *parent)
    : QObject(parent)
    , m_notifications(notifications)
{
}

void ComposeService::updateFromContainers(const QVector<Docker::ContainerSummary> &containers)
{
    QMap<QString, ComposeProject> grouped;
    for (const auto &c : containers) {
        if (c.composeProject.isEmpty()) {
            continue;
        }
        auto &proj = grouped[c.composeProject];
        proj.name = c.composeProject;
        if (proj.configFiles.isEmpty() && !c.composeConfigFiles.isEmpty()) {
            proj.configFiles = c.composeConfigFiles;
        }
        if (proj.workingDir.isEmpty() && !c.composeWorkingDir.isEmpty()) {
            proj.workingDir = c.composeWorkingDir;
        }
        ++proj.totalCount;
        if (c.state == QStringLiteral("running")) {
            ++proj.runningCount;
        }

        QVariantMap cm;
        cm.insert(QStringLiteral("id"), c.id);
        cm.insert(QStringLiteral("name"), c.name);
        cm.insert(QStringLiteral("service"), c.composeService);
        cm.insert(QStringLiteral("state"), c.state);
        cm.insert(QStringLiteral("status"), c.status);
        proj.containers.append(cm);
    }

    QVector<ComposeProject> list;
    list.reserve(grouped.size());
    for (auto it = grouped.begin(); it != grouped.end(); ++it) {
        list.append(it.value());
    }
    emit projectsUpdated(list);
}

QStringList ComposeService::buildBaseArgs(const QString &projectName,
                                          const QString &configFiles,
                                          const QString &profiles) const
{
    QStringList args{QStringLiteral("compose"), QStringLiteral("-p"), projectName};
    const QStringList files = configFiles.split(QLatin1Char(','), Qt::SkipEmptyParts);
    for (const QString &f : files) {
        const QString trimmed = f.trimmed();
        if (!trimmed.isEmpty() && QFile::exists(trimmed)) {
            args << QStringLiteral("-f") << trimmed;
        }
    }
    const QStringList profileList = profiles.split(QRegularExpression(QStringLiteral("[,\\s]+")), Qt::SkipEmptyParts);
    for (const QString &p : profileList) {
        const QString trimmed = p.trimmed();
        if (!trimmed.isEmpty()) {
            args << QStringLiteral("--profile") << trimmed;
        }
    }
    return args;
}

void ComposeService::runComposeAction(const QString &projectName,
                                      const QString &configFiles,
                                      const QString &workingDir,
                                      const QString &action,
                                      const QString &profiles)
{
    if (projectName.isEmpty() || m_busyProjects.contains(projectName)) {
        return;
    }

    m_busyProjects.insert(projectName);
    emit projectBusyChanged(projectName, true);

    auto *proc = new QProcess(this);
    if (!workingDir.isEmpty()) {
        proc->setWorkingDirectory(workingDir);
    }

    QStringList args = buildBaseArgs(projectName, configFiles, profiles);
    if (action == QStringLiteral("up")) {
        args << QStringLiteral("up") << QStringLiteral("-d");
    } else {
        args << action;
    }

    connect(proc, &QProcess::finished, this, [this, proc, projectName, action](int exitCode, QProcess::ExitStatus status) {
        m_busyProjects.remove(projectName);
        emit projectBusyChanged(projectName, false);
        const QString errOut = QString::fromUtf8(proc->readAllStandardError()).trimmed();
        proc->deleteLater();
        if (status != QProcess::NormalExit || exitCode != 0) {
            if (m_notifications) {
                m_notifications->showToast(
                    QStringLiteral("Compose %1 failed for %2: %3").arg(action, projectName, errOut.isEmpty() ? QStringLiteral("exit %1").arg(exitCode) : errOut),
                    QStringLiteral("error"), 5000);
            }
            return;
        }
        if (m_notifications) {
            m_notifications->showToast(QStringLiteral("Compose %1: %2").arg(action, projectName), QStringLiteral("success"));
        }
        emit actionCompleted();
    });

    connect(proc, &QProcess::errorOccurred, this, [this, proc, projectName](QProcess::ProcessError) {
        m_busyProjects.remove(projectName);
        emit projectBusyChanged(projectName, false);
        if (m_notifications) {
            m_notifications->showToast(QStringLiteral("Docker Compose plugin not available for %1").arg(projectName), QStringLiteral("error"));
        }
        proc->deleteLater();
    });

    proc->start(QStringLiteral("docker"), args);
}

void ComposeService::fetchProjectOutput(const QString &projectName,
                                        const QString &configFiles,
                                        const QString &workingDir,
                                        const QStringList &subArgs,
                                        std::function<void(const QString &, const QString &)> callback,
                                        const QString &profiles)
{
    auto *proc = new QProcess(this);
    if (!workingDir.isEmpty()) {
        proc->setWorkingDirectory(workingDir);
    }
    QStringList args = buildBaseArgs(projectName, configFiles, profiles);
    args << subArgs;

    connect(proc, &QProcess::finished, this, [proc, callback](int exitCode, QProcess::ExitStatus status) {
        const QString stdOut = QString::fromUtf8(proc->readAllStandardOutput());
        const QString stdErr = QString::fromUtf8(proc->readAllStandardError());
        proc->deleteLater();
        if (!callback) return;
        if (status != QProcess::NormalExit || exitCode != 0) {
            callback(stdOut, stdErr.isEmpty() ? QStringLiteral("Command exited with code %1").arg(exitCode) : stdErr);
            return;
        }
        callback(stdOut, QString());
    });

    proc->start(QStringLiteral("docker"), args);
}
