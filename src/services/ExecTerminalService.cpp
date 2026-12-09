#include "ExecTerminalService.h"

#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QRegularExpression>

ExecTerminalService::ExecTerminalService(DockerApiClient *api, QObject *parent)
    : QObject(parent)
    , m_api(api)
{
}

ExecTerminalService::~ExecTerminalService()
{
    closeSession();
}

bool ExecTerminalService::isConnected() const
{
    return m_socket && m_socket->state() == QLocalSocket::ConnectedState;
}

void ExecTerminalService::closeSession()
{
    if (m_socket) {
        m_socket->disconnect(this);
        if (m_socket->state() != QLocalSocket::UnconnectedState) {
            m_socket->abort();
        }
        m_socket->deleteLater();
        m_socket = nullptr;
    }
    m_headersSkipped = false;
    m_headerBuf.clear();
}

void ExecTerminalService::startSession(const QString &containerId)
{
    closeSession();
    if (containerId.isEmpty()) {
        return;
    }

    QJsonObject payload;
    payload.insert(QStringLiteral("AttachStdin"), true);
    payload.insert(QStringLiteral("AttachStdout"), true);
    payload.insert(QStringLiteral("AttachStderr"), true);
    payload.insert(QStringLiteral("Tty"), true);
    payload.insert(QStringLiteral("Cmd"), QJsonArray{
        QStringLiteral("/bin/sh"),
        QStringLiteral("-c"),
        QStringLiteral("if [ -x /bin/bash ]; then exec /bin/bash; else exec /bin/sh; fi")
    });

    m_api->postJson(QStringLiteral("/containers/%1/exec").arg(containerId), payload,
                    [this](const QJsonDocument &doc, const Docker::DockerError &err) {
        if (err.hasError() || !doc.isObject()) {
            emit sessionError(err.hasError() ? err.message : QStringLiteral("Failed to create exec instance"));
            return;
        }
        const QString execId = doc.object().value(QStringLiteral("Id")).toString();
        if (execId.isEmpty()) {
            emit sessionError(QStringLiteral("Docker returned empty exec ID"));
            return;
        }
        attachExec(execId);
    });
}

void ExecTerminalService::attachExec(const QString &execId)
{
    m_socket = new QLocalSocket(this);
    m_headersSkipped = false;
    m_headerBuf.clear();

    connect(m_socket, &QLocalSocket::connected, this, [this, execId]() {
        QJsonObject startBody;
        startBody.insert(QStringLiteral("Detach"), false);
        startBody.insert(QStringLiteral("Tty"), true);
        const QByteArray bodyBytes = QJsonDocument(startBody).toJson(QJsonDocument::Compact);

        QByteArray req;
        req.append("POST /exec/" + execId.toUtf8() + "/start HTTP/1.1\r\n");
        req.append("Host: localhost\r\n");
        req.append("Connection: Upgrade\r\n");
        req.append("Upgrade: tcp\r\n");
        req.append("Content-Type: application/json\r\n");
        req.append("Content-Length: " + QByteArray::number(bodyBytes.size()) + "\r\n\r\n");
        req.append(bodyBytes);

        m_socket->write(req);
        m_socket->flush();
        emit sessionStarted();
    });

    connect(m_socket, &QLocalSocket::readyRead, this, [this]() {
        const QByteArray data = m_socket->readAll();
        if (!m_headersSkipped) {
            m_headerBuf.append(data);
            const int idx = m_headerBuf.indexOf("\r\n\r\n");
            if (idx < 0) {
                return;
            }
            const QByteArray rest = m_headerBuf.mid(idx + 4);
            m_headerBuf.clear();
            m_headersSkipped = true;
            if (!rest.isEmpty()) {
                emit outputReceived(stripAnsi(QString::fromUtf8(rest)));
            }
        } else {
            emit outputReceived(stripAnsi(QString::fromUtf8(data)));
        }
    });

    connect(m_socket, &QLocalSocket::disconnected, this, [this]() {
        emit sessionClosed();
    });

    connect(m_socket, &QLocalSocket::errorOccurred, this, [this](QLocalSocket::LocalSocketError err) {
        if (err == QLocalSocket::PeerClosedError) {
            return;
        }
        emit sessionError(m_socket ? m_socket->errorString() : QStringLiteral("Terminal socket error"));
    });

    m_socket->connectToServer(m_api->socketPath());
}

void ExecTerminalService::sendInput(const QByteArray &bytes)
{
    if (isConnected()) {
        m_socket->write(bytes);
        m_socket->flush();
    }
}

QString ExecTerminalService::stripAnsi(const QString &input)
{
    static const QRegularExpression ansiRe(QStringLiteral("\\x1B\\[[0-9;?]*[ -/]*[@-~]|\\x1B\\][^\\x07]*\\x07"));
    QString clean = input;
    clean.remove(ansiRe);
    clean.remove(QLatin1Char('\r'));
    return clean;
}
