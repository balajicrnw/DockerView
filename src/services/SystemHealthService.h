#pragma once

#include "app/NotificationManager.h"
#include "docker/DockerApiClient.h"
#include "docker/DockerTypes.h"

#include <QObject>
#include <QTimer>

class SystemHealthService : public QObject
{
    Q_OBJECT
    Q_PROPERTY(bool connected READ connected NOTIFY stateChanged)
    Q_PROPERTY(bool checking READ checking NOTIFY stateChanged)
    Q_PROPERTY(QString engineVersion READ engineVersion NOTIFY stateChanged)
    Q_PROPERTY(QString apiVersion READ apiVersion NOTIFY stateChanged)
    Q_PROPERTY(QString osName READ osName NOTIFY stateChanged)
    Q_PROPERTY(QString architecture READ architecture NOTIFY stateChanged)
    Q_PROPERTY(QString dockerRootDir READ dockerRootDir NOTIFY stateChanged)
    Q_PROPERTY(QString socketPath READ socketPath CONSTANT)
    Q_PROPERTY(QString errorMessage READ errorMessage NOTIFY stateChanged)

public:
    explicit SystemHealthService(DockerApiClient *api,
                                 NotificationManager *notifications,
                                 QObject *parent = nullptr);

    bool connected() const { return m_info.connected; }
    bool checking() const { return m_checking; }
    QString engineVersion() const { return m_info.version; }
    QString apiVersion() const { return m_info.apiVersion; }
    QString osName() const { return m_info.os; }
    QString architecture() const { return m_info.architecture; }
    QString dockerRootDir() const { return m_info.dockerRootDir; }
    QString socketPath() const { return m_api->socketPath(); }
    QString errorMessage() const { return m_errorMessage; }

    const Docker::EngineInfo &engineInfo() const { return m_info; }

    Q_INVOKABLE void checkNow();

signals:
    void stateChanged();
    void engineInfoUpdated(const Docker::EngineInfo &info);

private:
    void fetchVersionAndInfo();

    DockerApiClient *m_api = nullptr;
    NotificationManager *m_notifications = nullptr;
    Docker::EngineInfo m_info;
    bool m_checking = false;
    QString m_errorMessage;
    QTimer m_pollTimer;
};
