#include "TerminalViewModel.h"

TerminalViewModel::TerminalViewModel(ExecTerminalService *service,
                                     NotificationManager *notifications,
                                     QObject *parent)
    : QObject(parent)
    , m_service(service)
    , m_notifications(notifications)
{
    connect(m_service, &ExecTerminalService::sessionStarted, this, [this]() {
        m_connected = true;
        emit sessionChanged();
    });

    connect(m_service, &ExecTerminalService::outputReceived, this, [this](const QString &chunk) {
        m_outputText.append(chunk);
        if (m_outputText.size() > MaxOutputChars) {
            m_outputText.remove(0, m_outputText.size() - MaxOutputChars);
        }
        emit outputChanged();
    });

    connect(m_service, &ExecTerminalService::sessionError, this, [this](const QString &err) {
        m_connected = false;
        emit sessionChanged();
        if (m_notifications) {
            m_notifications->showToast(err, QStringLiteral("error"));
        }
    });

    connect(m_service, &ExecTerminalService::sessionClosed, this, [this]() {
        m_connected = false;
        m_outputText.append(QStringLiteral("\n[Session closed]\n"));
        emit sessionChanged();
        emit outputChanged();
    });
}

void TerminalViewModel::connectToContainer(const QString &containerId, const QString &containerName)
{
    m_containerId = containerId;
    m_containerName = containerName;
    m_outputText = QStringLiteral("Connecting to %1 (/bin/bash with /bin/sh fallback)...\n").arg(containerName);
    m_connected = false;
    emit sessionChanged();
    emit outputChanged();
    m_service->startSession(containerId);
}

void TerminalViewModel::disconnectSession()
{
    m_service->closeSession();
    m_connected = false;
    emit sessionChanged();
}

void TerminalViewModel::sendCommand(const QString &command)
{
    if (!m_connected) {
        return;
    }
    QByteArray bytes = command.toUtf8();
    bytes.append('\n');
    m_service->sendInput(bytes);
}

void TerminalViewModel::sendInterrupt()
{
    if (m_connected) {
        m_service->sendInput(QByteArray(1, '\x03'));
    }
}

void TerminalViewModel::clearOutput()
{
    m_outputText.clear();
    emit outputChanged();
}
