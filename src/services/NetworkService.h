#pragma once

#include "app/NotificationManager.h"
#include "docker/DockerApiClient.h"
#include "docker/DockerTypes.h"

#include <QObject>
#include <QVector>
#include <functional>

class NetworkService : public QObject
{
    Q_OBJECT
public:
    explicit NetworkService(DockerApiClient *api,
                            NotificationManager *notifications,
                            QObject *parent = nullptr);

    bool isFetching() const { return m_fetching; }
    void fetchNetworks();
    void inspectNetwork(const QString &id, std::function<void(const QString &, const QString &)> callback);
    void createNetwork(const QString &name, const QString &driver);
    void removeNetwork(const QString &id, const QString &name);

signals:
    void networksUpdated(const QVector<Docker::NetworkSummary> &networks);
    void loadingChanged(bool loading);

private:
    DockerApiClient *m_api = nullptr;
    NotificationManager *m_notifications = nullptr;
    bool m_fetching = false;
};
