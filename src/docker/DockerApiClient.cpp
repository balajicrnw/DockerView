#include "DockerApiClient.h"

#include <QJsonParseError>

DockerApiClient::DockerApiClient(QObject *parent)
    : QObject(parent)
    , m_client(QStringLiteral("/var/run/docker.sock"), this)
{
}

Docker::DockerError DockerApiClient::extractError(const HttpResponse &resp)
{
    Docker::DockerError err;
    err.statusCode = resp.statusCode;
    err.isSocketError = resp.isSocketError;
    err.isPermissionError = resp.isPermissionError;

    if (!resp.errorString.isEmpty()) {
        err.message = resp.errorString;
        return err;
    }

    if (resp.statusCode >= 400) {
        QJsonParseError parseErr;
        const QJsonDocument doc = QJsonDocument::fromJson(resp.body, &parseErr);
        if (parseErr.error == QJsonParseError::NoError && doc.isObject()) {
            const QString msg = doc.object().value(QStringLiteral("message")).toString();
            if (!msg.isEmpty()) {
                err.message = msg;
                return err;
            }
        }
        err.message = QStringLiteral("Docker API returned HTTP %1").arg(resp.statusCode);
    }
    return err;
}

void DockerApiClient::ping(RawCallback callback)
{
    m_client.sendRequest(QStringLiteral("GET"), QStringLiteral("/_ping"), QByteArray(), QString(),
                         [callback](const HttpResponse &resp) {
        if (callback) {
            callback(resp, extractError(resp));
        }
    }, 4000);
}

void DockerApiClient::getJson(const QString &endpoint, JsonCallback callback, int timeoutMs)
{
    m_client.sendRequest(QStringLiteral("GET"), endpoint, QByteArray(), QString(),
                         [callback](const HttpResponse &resp) {
        Docker::DockerError err = extractError(resp);
        QJsonDocument doc;
        if (!err.hasError() && !resp.body.isEmpty()) {
            QJsonParseError parseErr;
            doc = QJsonDocument::fromJson(resp.body, &parseErr);
            if (parseErr.error != QJsonParseError::NoError) {
                err.message = QStringLiteral("Invalid JSON from Docker Engine: %1").arg(parseErr.errorString());
            }
        }
        if (callback) {
            callback(doc, err);
        }
    }, timeoutMs);
}

void DockerApiClient::postJson(const QString &endpoint, const QJsonObject &payload, JsonCallback callback, int timeoutMs)
{
    const QByteArray body = QJsonDocument(payload).toJson(QJsonDocument::Compact);
    m_client.sendRequest(QStringLiteral("POST"), endpoint, body, QStringLiteral("application/json"),
                         [callback](const HttpResponse &resp) {
        Docker::DockerError err = extractError(resp);
        QJsonDocument doc;
        if (!err.hasError() && !resp.body.isEmpty()) {
            QJsonParseError parseErr;
            doc = QJsonDocument::fromJson(resp.body, &parseErr);
        }
        if (callback) {
            callback(doc, err);
        }
    }, timeoutMs);
}

void DockerApiClient::postEmpty(const QString &endpoint, RawCallback callback, int timeoutMs)
{
    m_client.sendRequest(QStringLiteral("POST"), endpoint, QByteArray(), QString(),
                         [callback](const HttpResponse &resp) {
        if (callback) {
            callback(resp, extractError(resp));
        }
    }, timeoutMs);
}

void DockerApiClient::deleteResource(const QString &endpoint, RawCallback callback, int timeoutMs)
{
    m_client.sendRequest(QStringLiteral("DELETE"), endpoint, QByteArray(), QString(),
                         [callback](const HttpResponse &resp) {
        if (callback) {
            callback(resp, extractError(resp));
        }
    }, timeoutMs);
}

UnixSocketStream *DockerApiClient::openStream(const QString &method, const QString &endpoint)
{
    return m_client.openStream(method, endpoint);
}
