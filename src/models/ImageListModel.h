#pragma once

#include "app/NotificationManager.h"
#include "docker/DockerTypes.h"
#include "services/ImageService.h"

#include <QAbstractListModel>
#include <QVariantList>
#include <QVector>

class ImageListModel : public QAbstractListModel
{
    Q_OBJECT
    Q_PROPERTY(QString searchQuery READ searchQuery WRITE setSearchQuery NOTIFY filterChanged)
    Q_PROPERTY(QString sortKey READ sortKey NOTIFY sortChanged)
    Q_PROPERTY(bool sortAscending READ sortAscending NOTIFY sortChanged)
    Q_PROPERTY(int count READ rowCount NOTIFY countChanged)
    Q_PROPERTY(int totalCount READ totalCount NOTIFY countChanged)
    Q_PROPERTY(bool pulling READ pulling NOTIFY pullStateChanged)
    Q_PROPERTY(QString pullStatus READ pullStatus NOTIFY pullStateChanged)
    Q_PROPERTY(QVariantList registryResults READ registryResults NOTIFY registryChanged)
    Q_PROPERTY(bool searchingRegistry READ searchingRegistry NOTIFY registryChanged)
    Q_PROPERTY(bool loading READ loading NOTIFY loadingChanged)

public:
    enum Roles {
        IdRole = Qt::UserRole + 1,
        ShortIdRole,
        RepositoryRole,
        TagRole,
        SizeBytesRole,
        SizeTextRole,
        CreatedRole,
        CreatedTextRole
    };

    explicit ImageListModel(ImageService *service,
                            NotificationManager *notifications,
                            QObject *parent = nullptr);

    int rowCount(const QModelIndex &parent = QModelIndex()) const override;
    QVariant data(const QModelIndex &index, int role = Qt::DisplayRole) const override;
    QHash<int, QByteArray> roleNames() const override;

    QString searchQuery() const { return m_searchQuery; }
    void setSearchQuery(const QString &q);
    QString sortKey() const { return m_sortKey; }
    bool sortAscending() const { return m_sortAscending; }
    int totalCount() const { return m_allImages.size(); }
    bool pulling() const { return m_pulling; }
    QString pullStatus() const { return m_pullStatus; }
    QVariantList registryResults() const { return m_registryResults; }
    bool searchingRegistry() const { return m_searchingRegistry; }
    bool loading() const { return m_service ? m_service->isFetching() : false; }

    Q_INVOKABLE void refresh();
    Q_INVOKABLE void sortBy(const QString &key);
    Q_INVOKABLE void removeImage(const QString &id, const QString &label);
    Q_INVOKABLE void inspectImage(const QString &id, const QString &label);
    Q_INVOKABLE void viewLayers(const QString &id, const QString &label);
    Q_INVOKABLE void pullImage(const QString &imageRef);
    Q_INVOKABLE void searchRegistry(const QString &term);

signals:
    void filterChanged();
    void sortChanged();
    void countChanged();
    void pullStateChanged();
    void registryChanged();
    void loadingChanged();
    void inspectReady(const QString &title, const QString &content);

private slots:
    void onImagesUpdated(const QVector<Docker::ImageSummary> &images);

private:
    void rebuildFiltered();

    ImageService *m_service = nullptr;
    NotificationManager *m_notifications = nullptr;
    QVector<Docker::ImageSummary> m_allImages;
    QVector<Docker::ImageSummary> m_visibleImages;
    QString m_searchQuery;
    QString m_sortKey = QStringLiteral("repository");
    bool m_sortAscending = true;
    bool m_pulling = false;
    QString m_pullStatus;
    QVariantList m_registryResults;
    bool m_searchingRegistry = false;
};
