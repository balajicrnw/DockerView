#include "UnixSocketClient.h"

#include <QFileInfo>
#include <QTimer>

UnixSocketStream::UnixSocketStream(QLocalSocket *socket, QObject *parent)
    : QObject(parent)
    , m_socket(socket)
{
    m_socket->setParent(this);
    connect(m_socket, &QLocalSocket::readyRead, this, &UnixSocketStream::onReadyRead);
    connect(m_socket, &QLocalSocket::disconnected, this, &UnixSocketStream::onDisconnected);
    connect(m_socket, &QLocalSocket::errorOccurred, this, &UnixSocketStream::onSocketError);
}

UnixSocketStream::~UnixSocketStream()
{
    close();
}

void UnixSocketStream::close()
{
    if (m_socket) {
        m_socket->disconnect(this);
        if (m_socket->state() != QLocalSocket::UnconnectedState) {
            m_socket->abort();
        }
        m_socket->deleteLater();
        m_socket = nullptr;
    }
}

void UnixSocketStream::onReadyRead()
{
    if (!m_socket) {
        return;
    }
    m_buffer.append(m_socket->readAll());
    processBuffer();
}

void UnixSocketStream::onDisconnected()
{
    if (!m_buffer.isEmpty() && m_headersParsed) {
        if (m_isChunked) {
            decodeChunked();
        } else {
            emit dataReceived(m_buffer);
            m_buffer.clear();
        }
    }
    emit finished();
}

void UnixSocketStream::onSocketError(QLocalSocket::LocalSocketError err)
{
    if (err == QLocalSocket::PeerClosedError) {
        return;
    }
    emit errorOccurred(m_socket ? m_socket->errorString() : QStringLiteral("Unix socket stream error"));
}

void UnixSocketStream::processBuffer()
{
    if (!m_headersParsed) {
        const int headerEnd = m_buffer.indexOf("\r\n\r\n");
        if (headerEnd < 0) {
            return;
        }
        const QByteArray headerBlock = m_buffer.left(headerEnd);
        m_buffer.remove(0, headerEnd + 4);

        const QList<QByteArray> lines = headerBlock.split('\n');
        if (!lines.isEmpty()) {
            const QList<QByteArray> parts = lines.first().trimmed().split(' ');
            if (parts.size() >= 2) {
                m_statusCode = parts.at(1).toInt();
            }
        }
        for (int i = 1; i < lines.size(); ++i) {
            const QByteArray line = lines.at(i).trimmed().toLower();
            if (line.startsWith("transfer-encoding:") && line.contains("chunked")) {
                m_isChunked = true;
            }
        }

        m_headersParsed = true;
        emit headersReceived(m_statusCode, m_isChunked);
    }

    if (m_buffer.isEmpty()) {
        return;
    }

    if (m_isChunked) {
        decodeChunked();
    } else {
        emit dataReceived(m_buffer);
        m_buffer.clear();
    }
}

void UnixSocketStream::decodeChunked()
{
    while (!m_buffer.isEmpty()) {
        if (m_currentChunkRemaining < 0) {
            const int lineEnd = m_buffer.indexOf("\r\n");
            if (lineEnd < 0) {
                return;
            }
            QByteArray sizeLine = m_buffer.left(lineEnd).trimmed();
            const int semi = sizeLine.indexOf(';');
            if (semi >= 0) {
                sizeLine = sizeLine.left(semi);
            }
            bool ok = false;
            const qint64 chunkSize = sizeLine.toLongLong(&ok, 16);
            m_buffer.remove(0, lineEnd + 2);
            if (!ok) {
                emit errorOccurred(QStringLiteral("Invalid HTTP chunk size"));
                return;
            }
            if (chunkSize == 0) {
                m_buffer.clear();
                emit finished();
                return;
            }
            m_currentChunkRemaining = chunkSize;
        }

        if (m_buffer.size() < m_currentChunkRemaining + 2) {
            // Emit partial chunk data immediately for low-latency log/TTY streaming
            const qint64 avail = qMin<qint64>(m_buffer.size(), m_currentChunkRemaining);
            if (avail > 0) {
                emit dataReceived(m_buffer.left(avail));
                m_buffer.remove(0, avail);
                m_currentChunkRemaining -= avail;
            }
            return;
        }

        if (m_currentChunkRemaining > 0) {
            emit dataReceived(m_buffer.left(m_currentChunkRemaining));
            m_buffer.remove(0, m_currentChunkRemaining);
        }
        // Consume trailing CRLF after chunk payload
        if (m_buffer.startsWith("\r\n")) {
            m_buffer.remove(0, 2);
            m_currentChunkRemaining = -1;
        } else {
            return;
        }
    }
}

UnixSocketClient::UnixSocketClient(const QString &socketPath, QObject *parent)
    : QObject(parent)
    , m_socketPath(socketPath)
{
}

QByteArray UnixSocketClient::buildHttpRequest(const QString &method,
                                            const QString &path,
                                            const QByteArray &body,
                                            const QString &contentType) const
{
    QByteArray req;
    req.append(method.toUtf8());
    req.append(' ');
    req.append(path.toUtf8());
    req.append(" HTTP/1.1\r\n");
    req.append("Host: localhost\r\n");
    req.append("User-Agent: DockView/0.1\r\n");
    req.append("Connection: close\r\n");
    if (!body.isEmpty()) {
        req.append("Content-Type: ");
        req.append(contentType.isEmpty() ? QByteArray("application/json") : contentType.toUtf8());
        req.append("\r\nContent-Length: ");
        req.append(QByteArray::number(body.size()));
        req.append("\r\n");
    }
    req.append("\r\n");
    if (!body.isEmpty()) {
        req.append(body);
    }
    return req;
}

void UnixSocketClient::sendRequest(const QString &method,
                                   const QString &path,
                                   const QByteArray &body,
                                   const QString &contentType,
                                   ResponseCallback callback,
                                   int timeoutMs)
{
    const QFileInfo sockInfo(m_socketPath);
    if (!sockInfo.exists()) {
        HttpResponse resp;
        resp.isSocketError = true;
        resp.errorString = QStringLiteral("Docker socket not found at %1. Is Docker Engine installed and running?").arg(m_socketPath);
        if (callback) {
            callback(resp);
        }
        return;
    }

    auto *socket = new QLocalSocket(this);
    auto *rawBuffer = new QByteArray();
    auto *completed = new bool(false);
    auto *timer = new QTimer(socket);
    timer->setSingleShot(true);

    auto finishWith = [socket, rawBuffer, completed, timer, callback](const HttpResponse &resp) {
        if (*completed) {
            return;
        }
        *completed = true;
        timer->stop();
        socket->disconnect();
        socket->abort();
        socket->deleteLater();
        delete rawBuffer;
        delete completed;
        if (callback) {
            callback(resp);
        }
    };

    connect(timer, &QTimer::timeout, socket, [finishWith]() {
        HttpResponse resp;
        resp.isSocketError = true;
        resp.errorString = QStringLiteral("Request to Docker Engine timed out.");
        finishWith(resp);
    });

    connect(socket, &QLocalSocket::connected, socket, [this, socket, method, path, body, contentType]() {
        socket->write(buildHttpRequest(method, path, body, contentType));
        socket->flush();
    });

    connect(socket, &QLocalSocket::readyRead, socket, [socket, rawBuffer]() {
        rawBuffer->append(socket->readAll());
    });

    connect(socket, &QLocalSocket::disconnected, socket, [rawBuffer, finishWith]() {
        finishWith(parseHttpResponse(*rawBuffer));
    });

    connect(socket, &QLocalSocket::errorOccurred, socket, [socket, rawBuffer, finishWith, this](QLocalSocket::LocalSocketError err) {
        if (err == QLocalSocket::PeerClosedError && !rawBuffer->isEmpty()) {
            finishWith(parseHttpResponse(*rawBuffer));
            return;
        }
        HttpResponse resp;
        resp.isSocketError = true;
        if (err == QLocalSocket::SocketAccessError) {
            resp.isPermissionError = true;
            resp.errorString = QStringLiteral("Permission denied accessing %1. Add your user to the 'docker' group and re-login.").arg(m_socketPath);
        } else if (err == QLocalSocket::ConnectionRefusedError || err == QLocalSocket::ServerNotFoundError) {
            resp.errorString = QStringLiteral("Cannot connect to Docker Engine at %1. Ensure the docker service is running.").arg(m_socketPath);
        } else {
            resp.errorString = socket->errorString();
        }
        finishWith(resp);
    });

    timer->start(timeoutMs);
    socket->connectToServer(m_socketPath);
}

UnixSocketStream *UnixSocketClient::openStream(const QString &method,
                                               const QString &path,
                                               const QByteArray &body,
                                               const QString &contentType)
{
    auto *socket = new QLocalSocket();
    auto *stream = new UnixSocketStream(socket, this);

    connect(socket, &QLocalSocket::connected, stream, [this, socket, method, path, body, contentType]() {
        QByteArray req = buildHttpRequest(method, path, body, contentType);
        req.replace("Connection: close\r\n", "Connection: keep-alive\r\n");
        socket->write(req);
        socket->flush();
    });

    socket->connectToServer(m_socketPath);
    return stream;
}

HttpResponse UnixSocketClient::parseHttpResponse(const QByteArray &raw)
{
    HttpResponse resp;
    const int headerEnd = raw.indexOf("\r\n\r\n");
    if (headerEnd < 0) {
        resp.isSocketError = true;
        resp.errorString = QStringLiteral("Malformed HTTP response from Docker Engine.");
        return resp;
    }

    const QByteArray headerBlock = raw.left(headerEnd);
    const QByteArray bodyPart = raw.mid(headerEnd + 4);

    const QList<QByteArray> lines = headerBlock.split('\n');
    if (!lines.isEmpty()) {
        const QList<QByteArray> parts = lines.first().trimmed().split(' ');
        if (parts.size() >= 2) {
            resp.statusCode = parts.at(1).toInt();
        }
    }

    for (int i = 1; i < lines.size(); ++i) {
        const QByteArray lower = lines.at(i).trimmed().toLower();
        if (lower.startsWith("transfer-encoding:") && lower.contains("chunked")) {
            resp.isChunked = true;
        }
    }

    resp.body = resp.isChunked ? decodeChunkedBody(bodyPart) : bodyPart;
    return resp;
}

QByteArray UnixSocketClient::decodeChunkedBody(const QByteArray &encoded)
{
    QByteArray out;
    int pos = 0;
    while (pos < encoded.size()) {
        const int lineEnd = encoded.indexOf("\r\n", pos);
        if (lineEnd < 0) {
            break;
        }
        QByteArray sizeLine = encoded.mid(pos, lineEnd - pos).trimmed();
        const int semi = sizeLine.indexOf(';');
        if (semi >= 0) {
            sizeLine = sizeLine.left(semi);
        }
        bool ok = false;
        const int chunkSize = sizeLine.toInt(&ok, 16);
        if (!ok || chunkSize <= 0) {
            break;
        }
        const int dataStart = lineEnd + 2;
        if (dataStart + chunkSize > encoded.size()) {
            out.append(encoded.mid(dataStart));
            break;
        }
        out.append(encoded.mid(dataStart, chunkSize));
        pos = dataStart + chunkSize + 2;
    }
    return out;
}
