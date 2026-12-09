#pragma once

#include "app/NotificationManager.h"
#include "docker/DockerApiClient.h"
#include "docker/DockerTypes.h"

#include <QObject>
#include <QVariantList>
#include <QVector>
#include <functional>

class ImageService : public QObject
{
    Q_OBJECT
public:
    explicit ImageService(DockerApiClient *api,
                          NotificationManager *notifications,
                          QObject *parent = nullptr);

    bool isFetching() const { return m_fetching; }
    void fetchImages();
    void removeImage(const QString &id, const QString &label, bool force = false);
    void inspectImage(const QString &id, std::function<void(const QString &text, const QString &error)> callback);
    void fetchImageHistory(const QString &id, std::function<void(const QString &layersText, const QString &error)> callback);
    void pullImage(const QString &imageRef, std::function<void(bool success, const QString &message)> onFinished);
    void searchRegistry(const QString &term, std::function<void(const QVariantList &results, const QString &error)> callback);

    static QVector<Docker::ImageSummary> parseImagesJson(const QByteArray &jsonBytes);

signals:
    void imagesUpdated(const QVector<Docker::ImageSummary> &images);
    void pullProgress(const QString &statusLine);
    void loadingChanged(bool loading);

private:
    DockerApiClient *m_api = nullptr;
    NotificationManager *m_notifications = nullptr;
    bool m_fetching = false;
};
