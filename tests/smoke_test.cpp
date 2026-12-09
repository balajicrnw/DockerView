#include <QtTest/QtTest>

class SmokeTest : public QObject
{
    Q_OBJECT

private slots:
    void sanityCheck()
    {
        QVERIFY(true);
    }
};

QTEST_MAIN(SmokeTest)
#include "smoke_test.moc"
