#pragma once

#include "app/NotificationManager.h"
#include "docker/DockerTypes.h"
#include "services/LogStreamService.h"

#include <QAbstractListModel>
#include <QSet>
#include <QVector>
#include <deque>

class LogListModel : public QAbstractListModel
{
    Q_OBJECT
    Q_PROPERTY(QString containerId READ containerId NOTIFY containerChanged)
    Q_PROPERTY(QString containerName READ containerName NOTIFY containerChanged)
    Q_PROPERTY(bool paused READ paused WRITE setPaused NOTIFY stateChanged)
    Q_PROPERTY(bool autoScroll READ autoScroll WRITE setAutoScroll NOTIFY stateChanged)
    Q_PROPERTY(bool showTimestamps READ showTimestamps WRITE setShowTimestamps NOTIFY filterChanged)
    Q_PROPERTY(QString streamFilter READ streamFilter WRITE setStreamFilter NOTIFY filterChanged)
    Q_PROPERTY(QString searchQuery READ searchQuery WRITE setSearchQuery NOTIFY filterChanged)
    Q_PROPERTY(QString tailCount READ tailCount WRITE setTailCount NOTIFY stateChanged)
    Q_PROPERTY(int count READ rowCount NOTIFY countChanged)
    Q_PROPERTY(int totalBuffered READ totalBuffered NOTIFY countChanged)
    Q_PROPERTY(int selectedCount READ selectedCount NOTIFY selectionChanged)

public:
    enum Roles {
        IndexRole = Qt::UserRole + 1,
        StreamRole,
        TimestampRole,
        TextRole,
        FormattedRole,
        RichFormattedRole,
        SelectedRole
    };

    static constexpr int MaxBufferedLines = 10000;

    explicit LogListModel(LogStreamService *streamService,
                          NotificationManager *notifications,
                          QObject *parent = nullptr);

    int rowCount(const QModelIndex &parent = QModelIndex()) const override;
    QVariant data(const QModelIndex &index, int role = Qt::DisplayRole) const override;
    QHash<int, QByteArray> roleNames() const override;

    QString containerId() const { return m_containerId; }
    QString containerName() const { return m_containerName; }
    bool paused() const { return m_paused; }
    void setPaused(bool p);
    bool autoScroll() const { return m_autoScroll; }
    void setAutoScroll(bool a);
    bool showTimestamps() const { return m_showTimestamps; }
    void setShowTimestamps(bool s);
    QString streamFilter() const { return m_streamFilter; }
    void setStreamFilter(const QString &f);
    QString searchQuery() const { return m_searchQuery; }
    void setSearchQuery(const QString &q);
    QString tailCount() const { return m_tailCount; }
    void setTailCount(const QString &t);
    int totalBuffered() const { return static_cast<int>(m_ringBuffer.size()); }
    int selectedCount() const { return m_selectedIndices.size(); }

    Q_INVOKABLE void openContainer(const QString &containerId, const QString &containerName);
    Q_INVOKABLE void refresh();
    Q_INVOKABLE void clearLogs();
    Q_INVOKABLE void togglePause();
    Q_INVOKABLE void toggleSelectRow(int visibleRow);
    Q_INVOKABLE void clearSelection();
    Q_INVOKABLE void copyAllToClipboard();
    Q_INVOKABLE void copySelectedToClipboard();
    Q_INVOKABLE void saveLogsToFile(const QUrl &fileUrl);

    void appendLines(const QVector<Docker::LogLine> &lines);

signals:
    void containerChanged();
    void stateChanged();
    void filterChanged();
    void countChanged();
    void selectionChanged();

private:
    struct IndexedLogLine {
        int seq = 0;
        Docker::LogLine line;
    };

    bool matchesFilter(const Docker::LogLine &line) const;
    QString formatLine(const Docker::LogLine &line) const;
    QString formatRichLine(const Docker::LogLine &line) const;
    void rebuildVisible();

    LogStreamService *m_streamService = nullptr;
    NotificationManager *m_notifications = nullptr;

    QString m_containerId;
    QString m_containerName;
    bool m_paused = false;
    bool m_autoScroll = true;
    bool m_showTimestamps = true;
    QString m_streamFilter = QStringLiteral("all"); // all | stdout | stderr
    QString m_searchQuery;
    QString m_tailCount = QStringLiteral("500");

    std::deque<IndexedLogLine> m_ringBuffer;
    QVector<IndexedLogLine> m_visibleLines;
    QSet<int> m_selectedIndices; // stores seq IDs
    int m_nextSeq = 1;
};
