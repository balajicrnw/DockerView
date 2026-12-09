#pragma once

#include "app/NotificationManager.h"
#include "services/ExecTerminalService.h"

#include <QObject>

class TerminalViewModel : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QString containerId READ containerId NOTIFY sessionChanged)
    Q_PROPERTY(QString containerName READ containerName NOTIFY sessionChanged)
    Q_PROPERTY(bool connected READ connected NOTIFY sessionChanged)
    Q_PROPERTY(QString outputText READ outputText NOTIFY outputChanged)

public:
    explicit TerminalViewModel(ExecTerminalService *service,
                               NotificationManager *notifications,
                               QObject *parent = nullptr);

    QString containerId() const { return m_containerId; }
    QString containerName() const { return m_containerName; }
    bool connected() const { return m_connected; }
    QString outputText() const { return m_outputText; }

    Q_INVOKABLE void connectToContainer(const QString &containerId, const QString &containerName);
    Q_INVOKABLE void disconnectSession();
    Q_INVOKABLE void sendCommand(const QString &command);
    Q_INVOKABLE void sendInterrupt();
    Q_INVOKABLE void clearOutput();

signals:
    void sessionChanged();
    void outputChanged();

private:
    static constexpr int MaxOutputChars = 200000;

    ExecTerminalService *m_service = nullptr;
    NotificationManager *m_notifications = nullptr;
    QString m_containerId;
    QString m_containerName;
    bool m_connected = false;
    QString m_outputText;
};
