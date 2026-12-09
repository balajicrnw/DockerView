#pragma once

#include "app/NotificationManager.h"
#include "docker/DockerApiClient.h"
#include "docker/DockerTypes.h"

#include <QHash>
#include <QObject>
#include <QVector>
#include <functional>

class ContainerService : public QObject
{
    Q_OBJECT
public:
    explicit ContainerService(DockerApiClient *api,
                              NotificationManager *notifications,
                              QObject *parent = nullptr);

    void fetchContainers(std::function<void(const QVector<Docker::ContainerSummary> &)> onSuccess = nullptr);

    bool isContainerBusy(const QString &id) const;
    QString pendingActionFor(const QString &id) const;
    bool isFetching() const { return m_fetching; }

    void startContainer(const QString &id, const QString &name);
    void stopContainer(const QString &id, const QString &name);
    void restartContainer(const QString &id, const QString &name);
    void pauseContainer(const QString &id, const QString &name);
    void unpauseContainer(const QString &id, const QString &name);
    void removeContainer(const QString &id, const QString &name, bool force = true);
    void inspectContainer(const QString &id, std::function<void(const QString &prettyJson, const QString &error)> callback);

    static QVector<Docker::ContainerSummary> parseContainersJson(const QByteArray &jsonBytes);

signals:
    void containersUpdated(const QVector<Docker::ContainerSummary> &containers);
    void actionCompleted();
    void containerBusyChanged(const QString &id, bool busy, const QString &actionLabel);
    void loadingChanged(bool loading);
    void actionError(const QString &containerName, const QString &errorMessage);

private:
    void runSimpleAction(const QString &id,
                         const QString &endpoint,
                         const QString &verb,
                         const QString &pendingLabel,
                         const QString &name,
                         bool isDelete = false);

    DockerApiClient *m_api = nullptr;
    NotificationManager *m_notifications = nullptr;
    QHash<QString, QString> m_pendingActions;
    bool m_fetching = false;
};
