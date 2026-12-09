#include <QtTest/QtTest>
#include "services/LogStreamService.h"
#include "models/LogListModel.h"

class LogParserTest : public QObject
{
    Q_OBJECT

private slots:
    void demuxesStdoutAndStderrFrames()
    {
        QByteArray buf;
        const QByteArray outMsg = "2026-12-09T07:30:00.123Z Hello stdout\n";
        const QByteArray errMsg = "2026-12-09T07:30:01.456Z Error stderr\n";

        auto appendFrame = [&buf](char streamType, const QByteArray &payload) {
            buf.append(streamType);
            buf.append('\0');
            buf.append('\0');
            buf.append('\0');
            const quint32 len = static_cast<quint32>(payload.size());
            buf.append(static_cast<char>((len >> 24) & 0xFF));
            buf.append(static_cast<char>((len >> 16) & 0xFF));
            buf.append(static_cast<char>((len >> 8) & 0xFF));
            buf.append(static_cast<char>(len & 0xFF));
            buf.append(payload);
        };

        appendFrame(1, outMsg);
        appendFrame(2, errMsg);

        const auto lines = LogStreamService::demuxDockerStream(buf, false);
        QCOMPARE(lines.size(), 2);
        QCOMPARE(lines[0].stream, QStringLiteral("stdout"));
        QCOMPARE(lines[0].text, QStringLiteral("Hello stdout"));
        QCOMPARE(lines[1].stream, QStringLiteral("stderr"));
        QCOMPARE(lines[1].text, QStringLiteral("Error stderr"));
        QVERIFY(buf.isEmpty());
    }

    void enforcesRingBufferCap()
    {
        LogListModel model(nullptr, nullptr);
        QVector<Docker::LogLine> batch;
        batch.reserve(LogListModel::MaxBufferedLines + 50);
        for (int i = 0; i < LogListModel::MaxBufferedLines + 50; ++i) {
            batch.append({QStringLiteral("stdout"), QString(), QStringLiteral("line %1").arg(i)});
        }
        model.appendLines(batch);
        QCOMPARE(model.totalBuffered(), LogListModel::MaxBufferedLines);
        QCOMPARE(model.rowCount(), LogListModel::MaxBufferedLines);
    }
};

QTEST_MAIN(LogParserTest)
#include "log_parser_test.moc"
