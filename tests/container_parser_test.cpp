#include <QtTest/QtTest>
#include "services/ContainerService.h"

class ContainerParserTest : public QObject
{
    Q_OBJECT

private slots:
    void parsesContainerListPayload()
    {
        const QByteArray payload = R"([
            {
                "Id": "abc123def45678901234567890",
                "Names": ["/web-app"],
                "Image": "nginx:alpine",
                "State": "running",
                "Status": "Up 10 minutes",
                "Created": 1700000000,
                "Ports": [
                    {"PrivatePort": 80, "PublicPort": 8080, "Type": "tcp"},
                    {"PrivatePort": 80, "PublicPort": 8080, "Type": "tcp"}
                ],
                "Labels": {
                    "com.docker.compose.project": "demo"
                }
            }
        ])";

        const auto list = ContainerService::parseContainersJson(payload);
        QCOMPARE(list.size(), 1);
        QCOMPARE(list.first().shortId, QStringLiteral("abc123def456"));
        QCOMPARE(list.first().name, QStringLiteral("web-app"));
        QCOMPARE(list.first().image, QStringLiteral("nginx:alpine"));
        QCOMPARE(list.first().state, QStringLiteral("running"));
        QCOMPARE(list.first().portsText, QStringLiteral("8080:80/tcp"));
        QCOMPARE(list.first().composeProject, QStringLiteral("demo"));
    }
};

QTEST_MAIN(ContainerParserTest)
#include "container_parser_test.moc"
