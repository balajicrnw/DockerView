#pragma once

#include "DockerTypes.h"
#include "UnixSocketClient.h"

#include <QJsonDocument>
#include <QObject>
#include <functional>

class DockerApiClient : public QObject
{
    Q_OBJECT
public:
    explicit DockerApiClient(QObject *parent = nullptr);

    QString socketPath() const { return m_client.socketPath(); }

    using JsonCallback = std::function<void(const QJsonDocument &, const Docker::DockerError &)>;
    using RawCallback = std::function<void(const HttpResponse &, const Docker::DockerError &)>;

    void ping(RawCallback callback);
    void getJson(const QString &endpoint, JsonCallback callback, int timeoutMs = 10000);
    void postJson(const QString &endpoint, const QJsonObject &payload, JsonCallback callback, int timeoutMs = 15000);
    void postEmpty(const QString &endpoint, RawCallback callback, int timeoutMs = 15000);
    void deleteResource(const QString &endpoint, RawCallback callback, int timeoutMs = 15000);

    UnixSocketStream *openStream(const QString &method, const QString &endpoint);

private:
    static Docker::DockerError extractError(const HttpResponse &resp);

    UnixSocketClient m_client;
};
