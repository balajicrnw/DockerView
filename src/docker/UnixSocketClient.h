#pragma once

#include <QByteArray>
#include <QLocalSocket>
#include <QObject>
#include <QString>
#include <functional>

struct HttpResponse {
    int statusCode = 0;
    QByteArray body;
    QString errorString;
    bool isSocketError = false;
    bool isPermissionError = false;
    bool isChunked = false;
};

class UnixSocketStream : public QObject
{
    Q_OBJECT
public:
    explicit UnixSocketStream(QLocalSocket *socket, QObject *parent = nullptr);
    ~UnixSocketStream() override;

    void close();

signals:
    void headersReceived(int statusCode, bool isChunked);
    void dataReceived(const QByteArray &chunk);
    void finished();
    void errorOccurred(const QString &message);

private slots:
    void onReadyRead();
    void onDisconnected();
    void onSocketError(QLocalSocket::LocalSocketError err);

private:
    void processBuffer();
    void decodeChunked();

    QLocalSocket *m_socket = nullptr;
    QByteArray m_buffer;
    bool m_headersParsed = false;
    int m_statusCode = 0;
    bool m_isChunked = false;
    qint64 m_currentChunkRemaining = -1;
};

class UnixSocketClient : public QObject
{
    Q_OBJECT
public:
    explicit UnixSocketClient(const QString &socketPath = QStringLiteral("/var/run/docker.sock"),
                              QObject *parent = nullptr);

    QString socketPath() const { return m_socketPath; }
    void setSocketPath(const QString &path) { m_socketPath = path; }

    using ResponseCallback = std::function<void(const HttpResponse &)>;

    void sendRequest(const QString &method,
                     const QString &path,
                     const QByteArray &body,
                     const QString &contentType,
                     ResponseCallback callback,
                     int timeoutMs = 10000);

    UnixSocketStream *openStream(const QString &method,
                                 const QString &path,
                                 const QByteArray &body = QByteArray(),
                                 const QString &contentType = QString());

    static HttpResponse parseHttpResponse(const QByteArray &raw);
    static QByteArray decodeChunkedBody(const QByteArray &encoded);

private:
    QByteArray buildHttpRequest(const QString &method,
                                const QString &path,
                                const QByteArray &body,
                                const QString &contentType) const;

    QString m_socketPath;
};
