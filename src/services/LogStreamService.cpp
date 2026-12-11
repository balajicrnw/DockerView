#include "LogStreamService.h"

#include <QRegularExpression>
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

QString LogStreamService::stripAnsi(const QString &input)
{
    static const QRegularExpression ansiRe(QStringLiteral("\\x1B\\[[0-9;?]*[ -/]*[@-~]|\\x1B\\][^\\x07]*\\x07"));
    QString clean = input;
    clean.remove(ansiRe);
    return clean;
}

QString LogStreamService::ansiToHtml(const QString &input, const QString &defaultColor)
{
    static const QRegularExpression sgrRe(QStringLiteral("\\x1B\\[([0-9;]*)m"));
    static const QRegularExpression otherAnsiRe(QStringLiteral("\\x1B\\[[0-9;?]*[ -/]*[@-~]|\\x1B\\][^\\x07]*\\x07"));

    auto colorForCode = [](int code) -> QString {
        switch (code) {
        case 30: return QStringLiteral("#6E7681");
        case 31: return QStringLiteral("#EF4444");
        case 32: return QStringLiteral("#22C55E");
        case 33: return QStringLiteral("#F59E0B");
        case 34: return QStringLiteral("#60A5FA");
        case 35: return QStringLiteral("#C084FC");
        case 36: return QStringLiteral("#22D3EE");
        case 37: return QStringLiteral("#E6EDF3");
        case 90: return QStringLiteral("#8B949E");
        case 91: return QStringLiteral("#F87171");
        case 92: return QStringLiteral("#4ADE80");
        case 93: return QStringLiteral("#FBBF24");
        case 94: return QStringLiteral("#93C5FD");
        case 95: return QStringLiteral("#E879F9");
        case 96: return QStringLiteral("#67E8F9");
        case 97: return QStringLiteral("#FFFFFF");
        default: return QString();
        }
    };

    QString out;
    out.reserve(input.size() * 2);

    bool bold = false;
    bool dim = false;
    QString fgColor;

    auto appendEscapedSegment = [&](const QString &seg) {
        QString cleaned = seg;
        cleaned.remove(otherAnsiRe);
        if (cleaned.isEmpty()) {
            return;
        }
        const QString escaped = cleaned.toHtmlEscaped().replace(QLatin1Char(' '), QStringLiteral("&nbsp;"));
        const QString effectiveColor = !fgColor.isEmpty() ? fgColor : (dim ? QStringLiteral("#6E7681") : defaultColor);
        if (bold || dim || !fgColor.isEmpty()) {
            QString style = QStringLiteral("color:%1;").arg(effectiveColor);
            if (bold) {
                style += QStringLiteral("font-weight:700;");
            }
            out += QStringLiteral("<span style=\"%1\">%2</span>").arg(style, escaped);
        } else {
            out += escaped;
        }
    };

    int lastPos = 0;
    QRegularExpressionMatchIterator it = sgrRe.globalMatch(input);
    while (it.hasNext()) {
        const QRegularExpressionMatch match = it.next();
        if (match.capturedStart() > lastPos) {
            appendEscapedSegment(input.mid(lastPos, match.capturedStart() - lastPos));
        }

        const QString params = match.captured(1);
        const QStringList codes = params.isEmpty() ? QStringList{QStringLiteral("0")} : params.split(QLatin1Char(';'));
        for (const QString &cStr : codes) {
            bool ok = false;
            const int code = cStr.toInt(&ok);
            if (!ok) continue;
            if (code == 0) {
                bold = false;
                dim = false;
                fgColor.clear();
            } else if (code == 1) {
                bold = true;
            } else if (code == 2) {
                dim = true;
            } else if (code == 22) {
                bold = false;
                dim = false;
            } else if (code == 39) {
                fgColor.clear();
            } else {
                const QString col = colorForCode(code);
                if (!col.isEmpty()) {
                    fgColor = col;
                }
            }
        }
        lastPos = match.capturedEnd();
    }

    if (lastPos < input.size()) {
        appendEscapedSegment(input.mid(lastPos));
    }

    return out;
}

Docker::LogLine LogStreamService::parseLogTextLine(const QString &stream, const QString &rawLine)
{
    Docker::LogLine line;
    line.stream = stream;
    QString trimmed = rawLine;
    if (trimmed.endsWith(QLatin1Char('\r'))) {
        trimmed.chop(1);
    }

    QString bodyRaw;
    // Docker timestamps look like: 2026-12-09T07:30:00.123456789Z <message>
    const int spaceIdx = trimmed.indexOf(QLatin1Char(' '));
    if (spaceIdx >= 20 && trimmed.at(4) == QLatin1Char('-') && trimmed.at(10) == QLatin1Char('T')) {
        line.timestamp = trimmed.left(19).replace(QLatin1Char('T'), QLatin1Char(' '));
        bodyRaw = trimmed.mid(spaceIdx + 1);
    } else {
        bodyRaw = trimmed;
    }

    line.text = stripAnsi(bodyRaw);
    const QString defaultColor = (stream == QStringLiteral("stderr"))
                                     ? QStringLiteral("#FCA5A5")
                                     : QStringLiteral("#E6EDF3");
    line.richText = ansiToHtml(bodyRaw, defaultColor);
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
