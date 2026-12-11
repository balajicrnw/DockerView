#pragma once

#include "docker/DockerApiClient.h"
#include "docker/DockerTypes.h"

#include <QByteArray>
#include <QObject>
#include <QVector>

class LogStreamService : public QObject
{
    Q_OBJECT
public:
    explicit LogStreamService(DockerApiClient *api, QObject *parent = nullptr);
    ~LogStreamService() override;

    void startStreaming(const QString &containerId, const QString &tail = QStringLiteral("500"));
    void stopStreaming();
    bool isStreaming() const { return m_stream != nullptr; }

    static QVector<Docker::LogLine> demuxDockerStream(QByteArray &buffer, bool assumeRaw = false);
    static Docker::LogLine parseLogTextLine(const QString &stream, const QString &rawLine);
    static QString stripAnsi(const QString &input);
    static QString ansiToHtml(const QString &input, const QString &defaultColor = QStringLiteral("#E6EDF3"));

signals:
    void linesReceived(const QVector<Docker::LogLine> &lines);
    void streamError(const QString &message);
    void streamEnded();

private:
    DockerApiClient *m_api = nullptr;
    UnixSocketStream *m_stream = nullptr;
    QByteArray m_demuxBuffer;
    bool m_checkedTty = false;
    bool m_isTty = false;
};
