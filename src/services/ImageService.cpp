#include "ImageService.h"

#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QUrl>

ImageService::ImageService(DockerApiClient *api,
                           NotificationManager *notifications,
                           QObject *parent)
    : QObject(parent)
    , m_api(api)
    , m_notifications(notifications)
{
}

QVector<Docker::ImageSummary> ImageService::parseImagesJson(const QByteArray &jsonBytes)
{
    QVector<Docker::ImageSummary> result;
    const QJsonDocument doc = QJsonDocument::fromJson(jsonBytes);
    if (!doc.isArray()) {
        return result;
    }

    const QJsonArray arr = doc.array();
    for (const QJsonValue &val : arr) {
        if (!val.isObject()) {
            continue;
        }
        const QJsonObject obj = val.toObject();
        QString id = obj.value(QStringLiteral("Id")).toString();
        QString shortId = id.startsWith(QStringLiteral("sha256:")) ? id.mid(7, 12) : id.left(12);
        const qint64 size = static_cast<qint64>(obj.value(QStringLiteral("Size")).toDouble());
        const qint64 created = static_cast<qint64>(obj.value(QStringLiteral("Created")).toDouble());
        const int containers = obj.value(QStringLiteral("Containers")).toInt();

        const QJsonArray repoTags = obj.value(QStringLiteral("RepoTags")).toArray();
        if (repoTags.isEmpty()) {
            Docker::ImageSummary im;
            im.id = id;
            im.shortId = shortId;
            im.repository = QStringLiteral("<none>");
            im.tag = QStringLiteral("<none>");
            im.sizeBytes = size;
            im.created = created;
            im.containers = containers;
            result.append(im);
            continue;
        }

        for (const QJsonValue &rt : repoTags) {
            const QString full = rt.toString();
            const int colon = full.lastIndexOf(QLatin1Char(':'));
            Docker::ImageSummary im;
            im.id = id;
            im.shortId = shortId;
            if (colon > 0 && !full.mid(colon + 1).contains(QLatin1Char('/'))) {
                im.repository = full.left(colon);
                im.tag = full.mid(colon + 1);
            } else {
                im.repository = full;
                im.tag = QStringLiteral("latest");
            }
            im.sizeBytes = size;
            im.created = created;
            im.containers = containers;
            result.append(im);
        }
    }
    return result;
}

void ImageService::fetchImages()
{
    if (m_fetching) {
        return;
    }
    m_fetching = true;
    emit loadingChanged(true);

    m_api->getJson(QStringLiteral("/images/json"), [this](const QJsonDocument &doc, const Docker::DockerError &err) {
        m_fetching = false;
        emit loadingChanged(false);
        if (err.hasError() || !doc.isArray()) {
            return;
        }
        emit imagesUpdated(parseImagesJson(doc.toJson(QJsonDocument::Compact)));
    });
}

void ImageService::removeImage(const QString &id, const QString &label, bool force)
{
    const QString endpoint = QStringLiteral("/images/%1?force=%2").arg(id, force ? QStringLiteral("true") : QStringLiteral("false"));
    m_api->deleteResource(endpoint, [this, label](const HttpResponse &, const Docker::DockerError &err) {
        if (err.hasError()) {
            if (m_notifications) {
                m_notifications->showToast(QStringLiteral("Failed to remove %1: %2").arg(label, err.message), QStringLiteral("error"));
            }
            return;
        }
        if (m_notifications) {
            m_notifications->showToast(QStringLiteral("Removed image %1").arg(label), QStringLiteral("success"));
        }
        fetchImages();
    }, 20000);
}

void ImageService::inspectImage(const QString &id, std::function<void(const QString &, const QString &)> callback)
{
    m_api->getJson(QStringLiteral("/images/%1/json").arg(id),
                   [callback](const QJsonDocument &doc, const Docker::DockerError &err) {
        if (!callback) {
            return;
        }
        if (err.hasError()) {
            callback(QString(), err.message);
            return;
        }
        callback(QString::fromUtf8(doc.toJson(QJsonDocument::Indented)), QString());
    });
}

void ImageService::fetchImageHistory(const QString &id, std::function<void(const QString &, const QString &)> callback)
{
    m_api->getJson(QStringLiteral("/images/%1/history").arg(id),
                   [callback](const QJsonDocument &doc, const Docker::DockerError &err) {
        if (!callback) {
            return;
        }
        if (err.hasError() || !doc.isArray()) {
            callback(QString(), err.hasError() ? err.message : QStringLiteral("Invalid history response"));
            return;
        }
        QStringList lines;
        const QJsonArray arr = doc.array();
        for (int i = 0; i < arr.size(); ++i) {
            const QJsonObject layer = arr.at(i).toObject();
            const qint64 sz = static_cast<qint64>(layer.value(QStringLiteral("Size")).toDouble());
            const QString createdBy = layer.value(QStringLiteral("CreatedBy")).toString().simplified();
            const double mb = static_cast<double>(sz) / (1024.0 * 1024.0);
            lines.append(QStringLiteral("[%1] %2 MB — %3")
                             .arg(i + 1)
                             .arg(mb, 0, 'f', 2)
                             .arg(createdBy.isEmpty() ? QStringLiteral("<empty>") : createdBy));
        }
        callback(lines.join(QStringLiteral("\n\n")), QString());
    });
}

void ImageService::pullImage(const QString &imageRef, std::function<void(bool, const QString &)> onFinished)
{
    const QString trimmed = imageRef.trimmed();
    if (trimmed.isEmpty()) {
        if (onFinished) {
            onFinished(false, QStringLiteral("Image name cannot be empty."));
        }
        return;
    }

    const QString encoded = QString::fromUtf8(QUrl::toPercentEncoding(trimmed));
    const QString endpoint = QStringLiteral("/images/create?fromImage=%1").arg(encoded);
    UnixSocketStream *stream = m_api->openStream(QStringLiteral("POST"), endpoint);

    auto *lastError = new QString();
    auto *lineBuf = new QByteArray();

    connect(stream, &UnixSocketStream::dataReceived, this, [this, lastError, lineBuf](const QByteArray &chunk) {
        lineBuf->append(chunk);
        int pos = 0;
        while (true) {
            const int nl = lineBuf->indexOf('\n', pos);
            if (nl < 0) {
                break;
            }
            const QByteArray line = lineBuf->mid(pos, nl - pos).trimmed();
            pos = nl + 1;
            if (line.isEmpty()) {
                continue;
            }
            const QJsonDocument d = QJsonDocument::fromJson(line);
            if (d.isObject()) {
                const QJsonObject o = d.object();
                if (o.contains(QStringLiteral("error"))) {
                    *lastError = o.value(QStringLiteral("error")).toString();
                } else {
                    const QString status = o.value(QStringLiteral("status")).toString();
                    const QString progress = o.value(QStringLiteral("progress")).toString();
                    emit pullProgress(progress.isEmpty() ? status : QStringLiteral("%1 %2").arg(status, progress));
                }
            }
        }
        if (pos > 0) {
            lineBuf->remove(0, pos);
        }
    });

    connect(stream, &UnixSocketStream::errorOccurred, this, [stream, lastError, lineBuf, onFinished](const QString &msg) {
        const QString err = lastError->isEmpty() ? msg : *lastError;
        delete lastError;
        delete lineBuf;
        stream->deleteLater();
        if (onFinished) {
            onFinished(false, QStringLiteral("Offline or registry error: %1").arg(err));
        }
    });

    connect(stream, &UnixSocketStream::finished, this, [this, stream, lastError, lineBuf, trimmed, onFinished]() {
        const QString err = *lastError;
        delete lastError;
        delete lineBuf;
        stream->deleteLater();
        if (!err.isEmpty()) {
            if (onFinished) {
                onFinished(false, QStringLiteral("Pull failed (offline or invalid image): %1").arg(err));
            }
            return;
        }
        fetchImages();
        if (onFinished) {
            onFinished(true, QStringLiteral("Pulled %1").arg(trimmed));
        }
    });
}

void ImageService::searchRegistry(const QString &term,
                                  std::function<void(const QVariantList &, const QString &)> callback)
{
    const QString trimmed = term.trimmed();
    if (trimmed.isEmpty()) {
        if (callback) {
            callback({}, QString());
        }
        return;
    }

    const QString encoded = QString::fromUtf8(QUrl::toPercentEncoding(trimmed));
    m_api->getJson(QStringLiteral("/images/search?term=%1&limit=15").arg(encoded),
                   [callback](const QJsonDocument &doc, const Docker::DockerError &err) {
        if (!callback) {
            return;
        }
        if (err.hasError()) {
            callback({}, QStringLiteral("Registry search unavailable (offline or network error): %1").arg(err.message));
            return;
        }
        QVariantList out;
        if (doc.isArray()) {
            for (const QJsonValue &v : doc.array()) {
                const QJsonObject o = v.toObject();
                QVariantMap row;
                row.insert(QStringLiteral("name"), o.value(QStringLiteral("name")).toString());
                row.insert(QStringLiteral("description"), o.value(QStringLiteral("description")).toString());
                row.insert(QStringLiteral("stars"), o.value(QStringLiteral("star_count")).toInt());
                row.insert(QStringLiteral("official"), o.value(QStringLiteral("is_official")).toBool());
                out.append(row);
            }
        }
        callback(out, QString());
    }, 10000);
}
