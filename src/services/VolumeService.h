#pragma once

#include "app/NotificationManager.h"
#include "docker/DockerApiClient.h"
#include "docker/DockerTypes.h"

#include <QObject>
#include <QVector>
#include <functional>

class VolumeService : public QObject
{
    Q_OBJECT
public:
    explicit VolumeService(DockerApiClient *api,
                           NotificationManager *notifications,
                           QObject *parent = nullptr);

    bool isFetching() const { return m_fetching; }
    void fetchVolumes();
    void inspectVolume(const QString &name, std::function<void(const QString &, const QString &)> callback);
    void removeVolume(const QString &name);
    void pruneUnusedVolumes();

signals:
    void volumesUpdated(const QVector<Docker::VolumeSummary> &volumes);
    void loadingChanged(bool loading);

private:
    DockerApiClient *m_api = nullptr;
    NotificationManager *m_notifications = nullptr;
    bool m_fetching = false;
};
