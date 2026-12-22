// Reading the GitHub reply of the update check (AppUpdateCheck): only a
// published release tagged "vX.Y.Z" and newer than the running version is
// announced, compared as numbers.
#include <QtTest>

#include "AppUpdateCheck.h"

class TestUpdate : public QObject
{
    Q_OBJECT

private slots:
    void newerRelease_data()
    {
        QTest::addColumn<QByteArray>("reply");
        QTest::addColumn<QString>("current");
        QTest::addColumn<QString>("expected");

        QTest::newRow("newer") << QByteArray(R"({"tag_name":"v0.5.0"})") << "0.4.0" << "0.5.0";
        QTest::newRow("same") << QByteArray(R"({"tag_name":"v0.4.0"})") << "0.4.0" << "";
        QTest::newRow("older") << QByteArray(R"({"tag_name":"v0.3.0"})") << "0.4.0" << "";
        QTest::newRow("numbers, not text") << QByteArray(R"({"tag_name":"v0.10.0"})") << "0.9.0" << "0.10.0";
        QTest::newRow("prerelease") << QByteArray(R"({"tag_name":"v0.5.0","prerelease":true})") << "0.4.0" << "";
        QTest::newRow("draft") << QByteArray(R"({"tag_name":"v0.5.0","draft":true})") << "0.4.0" << "";
        QTest::newRow("tag without v") << QByteArray(R"({"tag_name":"0.5.0"})") << "0.4.0" << "";
        QTest::newRow("short tag") << QByteArray(R"({"tag_name":"v0.5"})") << "0.4.0" << "";
        QTest::newRow("suffix") << QByteArray(R"({"tag_name":"v0.5.0-rc1"})") << "0.4.0" << "";
        QTest::newRow("markup") << QByteArray(R"({"tag_name":"v9.9.9<script>"})") << "0.4.0" << "";
        QTest::newRow("not JSON") << QByteArray("<html>rate limited</html>") << "0.4.0" << "";
        QTest::newRow("error object") << QByteArray(R"({"message":"Not Found"})") << "0.4.0" << "";
    }

    void newerRelease()
    {
        QFETCH(QByteArray, reply);
        QFETCH(QString, current);
        QFETCH(QString, expected);
        QCOMPARE(AppUpdateCheck::newerRelease(reply, current), expected);
    }

    void newerVersion()
    {
        QCOMPARE(AppUpdateCheck::newerVersion("0.5.0", "0.4.0"), QString("0.5.0"));
        QCOMPARE(AppUpdateCheck::newerVersion("", "0.4.0"), QString());
        QCOMPARE(AppUpdateCheck::newerVersion("0.4.0", "0.4.0"), QString());
        QCOMPARE(AppUpdateCheck::newerVersion("1.0", "0.4.0"), QString());
    }

    void releasePage()
    {
        QCOMPARE(AppUpdateCheck::releasePage("0.5.0"),
                 QString("https://github.com/LokLakh-s/LCDHost-Revival/releases/tag/v0.5.0"));
    }
};

QTEST_GUILESS_MAIN(TestUpdate)
#include "tst_update.moc"
