#include <QtTest/QtTest>
#include "docker/UnixSocketClient.h"

class HttpParserTest : public QObject
{
    Q_OBJECT

private slots:
    void parsesStandardJsonResponse()
    {
        const QByteArray raw =
            "HTTP/1.1 200 OK\r\n"
            "Content-Type: application/json\r\n"
            "Content-Length: 15\r\n"
            "\r\n"
            "{\"ok\":true,\"n\":1}";

        const HttpResponse resp = UnixSocketClient::parseHttpResponse(raw);
        QCOMPARE(resp.statusCode, 200);
        QVERIFY(!resp.isChunked);
        QVERIFY(!resp.isSocketError);
        QCOMPARE(resp.body, QByteArray("{\"ok\":true,\"n\":1}"));
    }

    void decodesChunkedResponse()
    {
        const QByteArray raw =
            "HTTP/1.1 200 OK\r\n"
            "Transfer-Encoding: chunked\r\n"
            "\r\n"
            "5\r\nHello\r\n"
            "6\r\n World\r\n"
            "0\r\n\r\n";

        const HttpResponse resp = UnixSocketClient::parseHttpResponse(raw);
        QCOMPARE(resp.statusCode, 200);
        QVERIFY(resp.isChunked);
        QCOMPARE(resp.body, QByteArray("Hello World"));
    }

    void handlesMalformedResponse()
    {
        const HttpResponse resp = UnixSocketClient::parseHttpResponse("GARBAGE");
        QVERIFY(resp.isSocketError);
        QVERIFY(!resp.errorString.isEmpty());
    }
};

QTEST_MAIN(HttpParserTest)
#include "http_parser_test.moc"
