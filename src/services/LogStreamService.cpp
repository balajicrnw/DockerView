#include "LogStreamService.h"

#include <QtEndian>

LogStreamService::LogStreamService(DockerApiClient *api, QObject *parent)
    : QObject(parent)
    , m_api(api)
{
}

LogStreamService::~LogStreamService()
{
    stopStreaming();
}

void LogStreamService::stopStreaming()
{
    if (m_stream) {
        m_stream->disconnect(this);
        m_stream->close();
        m_stream->deleteLater();
        m_stream = nullptr;
    }
    m_demuxBuffer.clear();
    m_checkedTty = false;
    m_isTty = false;
}

void LogStreamService::startStreaming(const QString &containerId, const QString &tail)
{
    stopStreaming();
    if (containerId.isEmpty()) {
        return;
    }

    const QString tailParam = tail.isEmpty() ? QStringLiteral("500") : tail;
    const QString endpoint = QStringLiteral("/containers/%1/logs?follow=1&stdout=1&stderr=1&timestamps=1&tail=%2")
                                 .arg(containerId, tailParam);

    m_stream = m_api->openStream(QStringLiteral("GET"), endpoint);

    connect(m_stream, &UnixSocketStream::headersReceived, this, [this](int statusCode, bool) {
        if (statusCode >= 400) {
            emit streamError(QStringLiteral("Failed to stream logs (HTTP %1)").arg(statusCode));
            stopStreaming();
        }
    });

    connect(m_stream, &UnixSocketStream::dataReceived, this, [this](const QByteArray &chunk) {
        m_demuxBuffer.append(chunk);
        if (!m_checkedTty && !m_demuxBuffer.isEmpty()) {
            // Docker multiplexed header starts with stream type 0x01 (stdout) or 0x02 (stderr)
            // followed by 3 zero bytes [0x00, 0x00, 0x00].
            if (m_demuxBuffer.size() >= 4) {
                const uchar b0 = static_cast<uchar>(m_demuxBuffer.at(0));
                const bool hasMuxHeader = (b0 == 1 || b0 == 2 || b0 == 0)
                                          && m_demuxBuffer.at(1) == 0
                                          && m_demuxBuffer.at(2) == 0
                                          && m_demuxBuffer.at(3) == 0;
                m_isTty = !hasMuxHeader;
                m_checkedTty = true;
            } else {
                return;
            }
        }

        const QVector<Docker::LogLine> lines = demuxDockerStream(m_demuxBuffer, m_isTty);
        if (!lines.isEmpty()) {
            emit linesReceived(lines);
        }
    });

    connect(m_stream, &UnixSocketStream::errorOccurred, this, [this](const QString &msg) {
        emit streamError(msg);
    });

    connect(m_stream, &UnixSocketStream::finished, this, [this]() {
        emit streamEnded();
    });
}

Docker::LogLine LogStreamService::parseLogTextLine(const QString &stream, const QString &rawLine)
{
    Docker::LogLine line;
    line.stream = stream;
    QString trimmed = rawLine;
    if (trimmed.endsWith(QLatin1Char('\r'))) {
        trimmed.chop(1);
    }

    // Docker timestamps look like: 2026-12-09T07:30:00.123456789Z <message>
    const int spaceIdx = trimmed.indexOf(QLatin1Char(' '));
    if (spaceIdx >= 20 && trimmed.at(4) == QLatin1Char('-') && trimmed.at(10) == QLatin1Char('T')) {
        line.timestamp = trimmed.left(19).replace(QLatin1Char('T'), QLatin1Char(' '));
        line.text = trimmed.mid(spaceIdx + 1);
    } else {
        line.text = trimmed;
    }
    return line;
}

QVector<Docker::LogLine> LogStreamService::demuxDockerStream(QByteArray &buffer, bool assumeRaw)
{
    QVector<Docker::LogLine> out;
    if (assumeRaw) {
        int pos = 0;
        while (true) {
            const int nl = buffer.indexOf('\n', pos);
            if (nl < 0) {
                break;
            }
            const QString s = QString::fromUtf8(buffer.mid(pos, nl - pos));
            out.append(parseLogTextLine(QStringLiteral("stdout"), s));
            pos = nl + 1;
        }
        if (pos > 0) {
            buffer.remove(0, pos);
        }
        return out;
    }

    while (buffer.size() >= 8) {
        const uchar streamByte = static_cast<uchar>(buffer.at(0));
        const quint32 payloadLen = qFromBigEndian<quint32>(reinterpret_cast<const uchar *>(buffer.constData() + 4));
        if (buffer.size() < 8 + static_cast<int>(payloadLen)) {
            break;
        }

        const QByteArray payload = buffer.mid(8, static_cast<int>(payloadLen));
        buffer.remove(0, 8 + static_cast<int>(payloadLen));

        const QString streamName = (streamByte == 2) ? QStringLiteral("stderr") : QStringLiteral("stdout");
        const QList<QByteArray> rawLines = payload.split('\n');
        for (int i = 0; i < rawLines.size(); ++i) {
            const QByteArray &rl = rawLines.at(i);
            if (i == rawLines.size() - 1 && rl.isEmpty()) {
                continue;
            }
            out.append(parseLogTextLine(streamName, QString::fromUtf8(rl)));
        }
    }
    return out;
}
