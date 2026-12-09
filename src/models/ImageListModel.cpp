#include "ImageListModel.h"
#include "ContainerListModel.h"

#include <QDateTime>
#include <QTimer>
#include <algorithm>

ImageListModel::ImageListModel(ImageService *service,
                               NotificationManager *notifications,
                               QObject *parent)
    : QAbstractListModel(parent)
    , m_service(service)
    , m_notifications(notifications)
{
    connect(m_service, &ImageService::imagesUpdated, this, &ImageListModel::onImagesUpdated);
    connect(m_service, &ImageService::loadingChanged, this, &ImageListModel::loadingChanged);
    connect(m_service, &ImageService::pullProgress, this, [this](const QString &status) {
        m_pullStatus = status;
        emit pullStateChanged();
    });

    QTimer::singleShot(250, this, &ImageListModel::refresh);
}

int ImageListModel::rowCount(const QModelIndex &parent) const
{
    return parent.isValid() ? 0 : m_visibleImages.size();
}

QVariant ImageListModel::data(const QModelIndex &index, int role) const
{
    if (!index.isValid() || index.row() < 0 || index.row() >= m_visibleImages.size()) {
        return {};
    }
    const auto &im = m_visibleImages.at(index.row());
    switch (role) {
    case IdRole: return im.id;
    case ShortIdRole: return im.shortId;
    case RepositoryRole: return im.repository;
    case TagRole: return im.tag;
    case SizeBytesRole: return im.sizeBytes;
    case SizeTextRole: return ContainerListModel::formatBytes(im.sizeBytes);
    case CreatedRole: return im.created;
    case CreatedTextRole:
        return im.created > 0
                   ? QDateTime::fromSecsSinceEpoch(im.created).toString(QStringLiteral("yyyy-MM-dd HH:mm"))
                   : QStringLiteral("-");
    default: return {};
    }
}

QHash<int, QByteArray> ImageListModel::roleNames() const
{
    return {
        {IdRole, "imageId"},
        {ShortIdRole, "shortId"},
        {RepositoryRole, "repository"},
        {TagRole, "tag"},
        {SizeBytesRole, "sizeBytes"},
        {SizeTextRole, "sizeText"},
        {CreatedRole, "created"},
        {CreatedTextRole, "createdText"}
    };
}

void ImageListModel::setSearchQuery(const QString &q)
{
    if (m_searchQuery == q) {
        return;
    }
    m_searchQuery = q;
    emit filterChanged();
    rebuildFiltered();
}

void ImageListModel::sortBy(const QString &key)
{
    if (m_sortKey == key) {
        m_sortAscending = !m_sortAscending;
    } else {
        m_sortKey = key;
        m_sortAscending = true;
    }
    emit sortChanged();
    rebuildFiltered();
}

void ImageListModel::refresh()
{
    m_service->fetchImages();
}

void ImageListModel::removeImage(const QString &id, const QString &label)
{
    m_service->removeImage(id, label, false);
}

void ImageListModel::inspectImage(const QString &id, const QString &label)
{
    m_service->inspectImage(id, [this, label](const QString &text, const QString &err) {
        emit inspectReady(QStringLiteral("Inspect Image: %1").arg(label), err.isEmpty() ? text : err);
    });
}

void ImageListModel::viewLayers(const QString &id, const QString &label)
{
    m_service->fetchImageHistory(id, [this, label](const QString &text, const QString &err) {
        emit inspectReady(QStringLiteral("Image Layers: %1").arg(label), err.isEmpty() ? text : err);
    });
}

void ImageListModel::pullImage(const QString &imageRef)
{
    if (m_pulling) {
        return;
    }
    m_pulling = true;
    m_pullStatus = QStringLiteral("Pulling %1...").arg(imageRef);
    emit pullStateChanged();

    m_service->pullImage(imageRef, [this](bool ok, const QString &msg) {
        m_pulling = false;
        m_pullStatus.clear();
        emit pullStateChanged();
        if (m_notifications) {
            m_notifications->showToast(msg, ok ? QStringLiteral("success") : QStringLiteral("error"), 5000);
        }
    });
}

void ImageListModel::searchRegistry(const QString &term)
{
    m_searchingRegistry = true;
    emit registryChanged();

    m_service->searchRegistry(term, [this](const QVariantList &results, const QString &err) {
        m_searchingRegistry = false;
        m_registryResults = results;
        emit registryChanged();
        if (!err.isEmpty() && m_notifications) {
            m_notifications->showToast(err, QStringLiteral("warning"), 5000);
        }
    });
}

void ImageListModel::onImagesUpdated(const QVector<Docker::ImageSummary> &images)
{
    m_allImages = images;
    rebuildFiltered();
}

void ImageListModel::rebuildFiltered()
{
    QVector<Docker::ImageSummary> filtered;
    const QString q = m_searchQuery.trimmed().toLower();
    for (const auto &im : m_allImages) {
        if (!q.isEmpty()) {
            const bool match = im.repository.toLower().contains(q)
                               || im.tag.toLower().contains(q)
                               || im.shortId.toLower().contains(q);
            if (!match) {
                continue;
            }
        }
        filtered.append(im);
    }

    std::sort(filtered.begin(), filtered.end(), [this](const Docker::ImageSummary &a, const Docker::ImageSummary &b) {
        int cmp = 0;
        if (m_sortKey == QStringLiteral("tag")) cmp = a.tag.compare(b.tag, Qt::CaseInsensitive);
        else if (m_sortKey == QStringLiteral("size")) cmp = (a.sizeBytes < b.sizeBytes) ? -1 : (a.sizeBytes > b.sizeBytes ? 1 : 0);
        else if (m_sortKey == QStringLiteral("created")) cmp = (a.created < b.created) ? -1 : (a.created > b.created ? 1 : 0);
        else cmp = a.repository.compare(b.repository, Qt::CaseInsensitive);
        return m_sortAscending ? (cmp < 0) : (cmp > 0);
    });

    beginResetModel();
    m_visibleImages = std::move(filtered);
    endResetModel();
    emit countChanged();
}
