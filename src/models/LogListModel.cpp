#include "LogListModel.h"

#include <QClipboard>
#include <QFile>
#include <QGuiApplication>
#include <QUrl>

LogListModel::LogListModel(LogStreamService *streamService,
                           NotificationManager *notifications,
                           QObject *parent)
    : QAbstractListModel(parent)
    , m_streamService(streamService)
    , m_notifications(notifications)
{
    if (m_streamService) {
        connect(m_streamService, &LogStreamService::linesReceived,
                this, &LogListModel::appendLines);
        connect(m_streamService, &LogStreamService::streamError,
                this, [this](const QString &msg) {
            if (m_notifications) {
                m_notifications->showToast(msg, QStringLiteral("error"));
            }
        });
    }
}

int LogListModel::rowCount(const QModelIndex &parent) const
{
    return parent.isValid() ? 0 : m_visibleLines.size();
}

QVariant LogListModel::data(const QModelIndex &index, int role) const
{
    if (!index.isValid() || index.row() < 0 || index.row() >= m_visibleLines.size()) {
        return {};
    }
    const auto &item = m_visibleLines.at(index.row());
    switch (role) {
    case IndexRole: return item.seq;
    case StreamRole: return item.line.stream;
    case TimestampRole: return item.line.timestamp;
    case TextRole: return item.line.text;
    case FormattedRole: return formatLine(item.line);
    case RichFormattedRole: return formatRichLine(item.line);
    case SelectedRole: return m_selectedIndices.contains(item.seq);
    default: return {};
    }
}

QHash<int, QByteArray> LogListModel::roleNames() const
{
    return {
        {IndexRole, "seq"},
        {StreamRole, "stream"},
        {TimestampRole, "timestamp"},
        {TextRole, "text"},
        {FormattedRole, "formatted"},
        {RichFormattedRole, "richFormatted"},
        {SelectedRole, "selected"}
    };
}

void LogListModel::openContainer(const QString &containerId, const QString &containerName)
{
    m_containerId = containerId;
    m_containerName = containerName;
    m_paused = false;
    emit containerChanged();
    emit stateChanged();
    refresh();
}

void LogListModel::refresh()
{
    if (m_containerId.isEmpty() || !m_streamService) {
        return;
    }
    clearLogs();
    m_streamService->startStreaming(m_containerId, m_tailCount);
}

void LogListModel::clearLogs()
{
    // Only clears the UI ring buffer — never deletes Docker container logs or stops the container.
    beginResetModel();
    m_ringBuffer.clear();
    m_visibleLines.clear();
    m_selectedIndices.clear();
    endResetModel();
    emit countChanged();
    emit selectionChanged();
}

void LogListModel::setPaused(bool p)
{
    if (m_paused == p) {
        return;
    }
    m_paused = p;
    emit stateChanged();
}

void LogListModel::togglePause()
{
    setPaused(!m_paused);
}

void LogListModel::setAutoScroll(bool a)
{
    if (m_autoScroll == a) {
        return;
    }
    m_autoScroll = a;
    emit stateChanged();
}

void LogListModel::setShowTimestamps(bool s)
{
    if (m_showTimestamps == s) {
        return;
    }
    m_showTimestamps = s;
    emit filterChanged();
    if (!m_visibleLines.isEmpty()) {
        emit dataChanged(index(0), index(m_visibleLines.size() - 1), {FormattedRole, RichFormattedRole});
    }
}

void LogListModel::setStreamFilter(const QString &f)
{
    if (m_streamFilter == f) {
        return;
    }
    m_streamFilter = f;
    emit filterChanged();
    rebuildVisible();
}

void LogListModel::setSearchQuery(const QString &q)
{
    if (m_searchQuery == q) {
        return;
    }
    m_searchQuery = q;
    emit filterChanged();
    rebuildVisible();
}

void LogListModel::setTailCount(const QString &t)
{
    if (m_tailCount == t) {
        return;
    }
    m_tailCount = t;
    emit stateChanged();
    refresh();
}

void LogListModel::toggleSelectRow(int visibleRow)
{
    if (visibleRow < 0 || visibleRow >= m_visibleLines.size()) {
        return;
    }
    const int seq = m_visibleLines.at(visibleRow).seq;
    if (m_selectedIndices.contains(seq)) {
        m_selectedIndices.remove(seq);
    } else {
        m_selectedIndices.insert(seq);
    }
    const QModelIndex idx = index(visibleRow);
    emit dataChanged(idx, idx, {SelectedRole});
    emit selectionChanged();
}

void LogListModel::clearSelection()
{
    if (m_selectedIndices.isEmpty()) {
        return;
    }
    m_selectedIndices.clear();
    if (!m_visibleLines.isEmpty()) {
        emit dataChanged(index(0), index(m_visibleLines.size() - 1), {SelectedRole});
    }
    emit selectionChanged();
}

void LogListModel::appendLines(const QVector<Docker::LogLine> &lines)
{
    if (m_paused || lines.isEmpty()) {
        return;
    }

    int dropped = 0;
    QVector<IndexedLogLine> addedVisible;
    for (const auto &l : lines) {
        if (static_cast<int>(m_ringBuffer.size()) >= MaxBufferedLines) {
            m_selectedIndices.remove(m_ringBuffer.front().seq);
            m_ringBuffer.pop_front();
            ++dropped;
        }
        IndexedLogLine item{m_nextSeq++, l};
        m_ringBuffer.push_back(item);
        if (matchesFilter(l)) {
            addedVisible.append(item);
        }
    }

    if (dropped > 0) {
        rebuildVisible();
        return;
    }

    if (!addedVisible.isEmpty()) {
        const int first = m_visibleLines.size();
        const int last = first + addedVisible.size() - 1;
        beginInsertRows(QModelIndex(), first, last);
        m_visibleLines.append(addedVisible);
        endInsertRows();
    }
    emit countChanged();
}

bool LogListModel::matchesFilter(const Docker::LogLine &line) const
{
    if (m_streamFilter != QStringLiteral("all") && line.stream != m_streamFilter) {
        return false;
    }
    if (!m_searchQuery.trimmed().isEmpty()) {
        return line.text.contains(m_searchQuery.trimmed(), Qt::CaseInsensitive)
               || line.timestamp.contains(m_searchQuery.trimmed(), Qt::CaseInsensitive);
    }
    return true;
}

QString LogListModel::formatLine(const Docker::LogLine &line) const
{
    if (m_showTimestamps && !line.timestamp.isEmpty()) {
        return QStringLiteral("[%1] %2").arg(line.timestamp, line.text);
    }
    return line.text;
}

QString LogListModel::formatRichLine(const Docker::LogLine &line) const
{
    const QString body = line.richText.isEmpty() ? line.text.toHtmlEscaped() : line.richText;
    if (m_showTimestamps && !line.timestamp.isEmpty()) {
        return QStringLiteral("<span style=\"color:#6E7681;\">[%1]</span> %2")
            .arg(line.timestamp.toHtmlEscaped(), body);
    }
    return body;
}

void LogListModel::rebuildVisible()
{
    beginResetModel();
    m_visibleLines.clear();
    for (const auto &item : m_ringBuffer) {
        if (matchesFilter(item.line)) {
            m_visibleLines.append(item);
        }
    }
    endResetModel();
    emit countChanged();
}

void LogListModel::copyAllToClipboard()
{
    QClipboard *cb = QGuiApplication::clipboard();
    if (!cb || m_visibleLines.isEmpty()) {
        if (m_notifications) {
            m_notifications->showToast(QStringLiteral("No logs available to copy"), QStringLiteral("warning"));
        }
        return;
    }
    QStringList out;
    out.reserve(m_visibleLines.size());
    for (const auto &item : m_visibleLines) {
        out.append(formatLine(item.line));
    }
    cb->setText(out.join(QLatin1Char('\n')));
    if (m_notifications) {
        m_notifications->showToast(QStringLiteral("Copied %1 log lines to clipboard").arg(out.size()), QStringLiteral("success"));
    }
}

void LogListModel::copySelectedToClipboard()
{
    QClipboard *cb = QGuiApplication::clipboard();
    if (!cb || m_selectedIndices.isEmpty()) {
        if (m_notifications) {
            m_notifications->showToast(QStringLiteral("Select one or more log lines first"), QStringLiteral("warning"));
        }
        return;
    }
    QStringList out;
    for (const auto &item : m_visibleLines) {
        if (m_selectedIndices.contains(item.seq)) {
            out.append(formatLine(item.line));
        }
    }
    cb->setText(out.join(QLatin1Char('\n')));
    if (m_notifications) {
        m_notifications->showToast(QStringLiteral("Copied %1 selected lines").arg(out.size()), QStringLiteral("success"));
    }
}

void LogListModel::saveLogsToFile(const QUrl &fileUrl)
{
    const QString path = fileUrl.isLocalFile() ? fileUrl.toLocalFile() : fileUrl.toString();
    if (path.isEmpty()) {
        return;
    }
    QFile file(path);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text)) {
        if (m_notifications) {
            m_notifications->showToast(QStringLiteral("Failed to save logs: %1").arg(file.errorString()), QStringLiteral("error"));
        }
        return;
    }
    QStringList out;
    out.reserve(m_visibleLines.size());
    for (const auto &item : m_visibleLines) {
        out.append(formatLine(item.line));
    }
    file.write(out.join(QLatin1Char('\n')).toUtf8());
    file.write("\n");
    file.close();
    if (m_notifications) {
        m_notifications->showToast(QStringLiteral("Saved logs to %1").arg(path), QStringLiteral("success"));
    }
}
