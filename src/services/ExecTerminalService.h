#pragma once

#include "docker/DockerApiClient.h"

#include <QLocalSocket>
#include <QObject>

class ExecTerminalService : public QObject
{
    Q_OBJECT
public:
    explicit ExecTerminalService(DockerApiClient *api, QObject *parent = nullptr);
    ~ExecTerminalService() override;

    void startSession(const QString &containerId);
    void sendInput(const QByteArray &bytes);
    void closeSession();
    bool isConnected() const;

signals:
    void sessionStarted();
    void outputReceived(const QString &text);
    void sessionError(const QString &message);
    void sessionClosed();

private:
    void attachExec(const QString &execId);
    static QString stripAnsi(const QString &input);

    DockerApiClient *m_api = nullptr;
    QLocalSocket *m_socket = nullptr;
    bool m_headersSkipped = false;
    QByteArray m_headerBuf;
};
