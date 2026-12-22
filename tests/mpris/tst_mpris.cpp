// The MPRIS reader of the Now Playing plugin (Linux), against fake players on
// a private session bus: CTest runs it under dbus-run-session.

#include <QDBusAbstractAdaptor>
#include <QDBusConnection>
#include <QFile>
#include <QTemporaryDir>
#include <QTest>
#include <QUrl>

#include "SystemMediaSession.h"

namespace
{
    // org.mpris.MediaPlayer2: the name of the player.
    class FakeRoot : public QDBusAbstractAdaptor
    {
        Q_OBJECT
        Q_CLASSINFO("D-Bus Interface", "org.mpris.MediaPlayer2")
        Q_PROPERTY(QString Identity READ identity)

    public:
        FakeRoot(QObject *parent, const QString &identity) : QDBusAbstractAdaptor(parent), identity_(identity) {}
        QString identity() const { return identity_; }

    private:
        QString identity_;
    };

    // org.mpris.MediaPlayer2.Player: what plays, and the commands.
    class FakePlayer : public QDBusAbstractAdaptor
    {
        Q_OBJECT
        Q_CLASSINFO("D-Bus Interface", "org.mpris.MediaPlayer2.Player")
        Q_PROPERTY(QString PlaybackStatus READ playbackStatus)
        Q_PROPERTY(QVariantMap Metadata READ metadata)
        Q_PROPERTY(qlonglong Position READ position)

    public:
        explicit FakePlayer(QObject *parent) : QDBusAbstractAdaptor(parent) {}
        QString playbackStatus() const { return status; }
        QVariantMap metadata() const { return meta; }
        qlonglong position() const { return pos; }

        QString status = QStringLiteral("Playing");
        QVariantMap meta;
        qlonglong pos = 0;
        QStringList calls;

    public Q_SLOTS:
        void Play() { calls << QStringLiteral("Play"); }
        void Pause() { calls << QStringLiteral("Pause"); }
        void Stop() { calls << QStringLiteral("Stop"); }
        void Next() { calls << QStringLiteral("Next"); }
        void Previous() { calls << QStringLiteral("Previous"); }
    };

    // A player on its own connection, as a separate program would be.
    struct Fake
    {
        Fake(const QString &connection, const QString &suffix, const QString &identity)
            : name(connection),
              bus(QDBusConnection::connectToBus(QDBusConnection::SessionBus, connection))
        {
            new FakeRoot(&object, identity);
            player = new FakePlayer(&object);
            bus.registerObject(QStringLiteral("/org/mpris/MediaPlayer2"), &object);
            registered = bus.registerService(QStringLiteral("org.mpris.MediaPlayer2.") + suffix);
        }
        ~Fake()
        {
            bus.unregisterObject(QStringLiteral("/org/mpris/MediaPlayer2"));
            QDBusConnection::disconnectFromBus(name);
        }

        QString name;
        QDBusConnection bus;
        QObject object;
        FakePlayer *player = nullptr;
        bool registered = false;
    };

    SystemMediaSnapshot current()
    {
        SystemMediaSnapshot snapshot;
        SystemMedia::snapshot(snapshot);
        return snapshot;
    }

    QString text(const std::wstring &value) { return QString::fromStdWString(value); }
}

class tst_mpris : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void initTestCase()
    {
        QVERIFY2(QDBusConnection::sessionBus().isConnected(), "run under dbus-run-session");
    }

    void noPlayer()
    {
        current(); // starts the reader
        QTest::qWait(1200);
        QVERIFY(!current().active);
    }

    void readsThePlayer()
    {
        Fake fake(QStringLiteral("fake1"), QStringLiteral("fake1"), QStringLiteral("Fake Player"));
        QVERIFY(fake.registered);
        fake.player->meta = {
            { QStringLiteral("xesam:title"), QStringLiteral("Song") },
            { QStringLiteral("xesam:artist"), QStringList{ QStringLiteral("Ann"), QStringLiteral("Bob") } },
            { QStringLiteral("xesam:album"), QStringLiteral("Album") },
            { QStringLiteral("mpris:length"), qlonglong(245000000) },
        };
        fake.player->pos = 12500000;

        QVERIFY(QTest::qWaitFor([] { return text(current().title) == QLatin1String("Song"); }, 5000));
        const SystemMediaSnapshot snapshot = current();
        QVERIFY(snapshot.active);
        QCOMPARE(text(snapshot.app), QStringLiteral("Fake Player"));
        QCOMPARE(text(snapshot.artist), QStringLiteral("Ann, Bob"));
        QCOMPARE(text(snapshot.album), QStringLiteral("Album"));
        QCOMPARE(snapshot.status, 1);
        QCOMPARE(snapshot.duration, 245u);
        QCOMPARE(snapshot.position, 12u);

        // A new track is counted, and the commands reach the player.
        const unsigned track = snapshot.track;
        fake.player->meta[QStringLiteral("xesam:title")] = QStringLiteral("Next song");
        QVERIFY(QTest::qWaitFor([] { return text(current().title) == QLatin1String("Next song"); }, 5000));
        QVERIFY(current().track != track);
        SystemMedia::command(SystemMedia::Next);
        SystemMedia::command(SystemMedia::Pause);
        QVERIFY(QTest::qWaitFor([&] { return fake.player->calls.size() == 2; }, 5000));
        QCOMPARE(fake.player->calls, (QStringList{ QStringLiteral("Next"), QStringLiteral("Pause") }));
    }

    void readsTheCover()
    {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        const QByteArray image("not really a PNG, but bytes all the same");
        QFile file(dir.filePath(QStringLiteral("cover.png")));
        QVERIFY(file.open(QIODevice::WriteOnly));
        file.write(image);
        file.close();

        Fake fake(QStringLiteral("fake2"), QStringLiteral("fake2"), QStringLiteral("Covers"));
        QVERIFY(fake.registered);
        fake.player->meta = {
            { QStringLiteral("xesam:title"), QStringLiteral("With cover") },
            { QStringLiteral("mpris:artUrl"), QUrl::fromLocalFile(file.fileName()).toString() },
        };
        QVERIFY(QTest::qWaitFor([] { return !current().cover.empty(); }, 5000));
        const SystemMediaSnapshot snapshot = current();
        QCOMPARE(QByteArray(reinterpret_cast<const char *>(snapshot.cover.data()), qsizetype(snapshot.cover.size())), image);

        // No cover any more: the old one goes.
        const unsigned version = snapshot.coverVersion;
        fake.player->meta.remove(QStringLiteral("mpris:artUrl"));
        QVERIFY(QTest::qWaitFor([] { return current().cover.empty(); }, 5000));
        QVERIFY(current().coverVersion != version);
    }

    void prefersThePlayingPlayer()
    {
        Fake paused(QStringLiteral("fake3"), QStringLiteral("aaa"), QStringLiteral("Paused one"));
        paused.player->status = QStringLiteral("Paused");
        paused.player->meta = { { QStringLiteral("xesam:title"), QStringLiteral("Paused song") } };
        Fake playing(QStringLiteral("fake4"), QStringLiteral("zzz"), QStringLiteral("Playing one"));
        playing.player->meta = { { QStringLiteral("xesam:title"), QStringLiteral("Playing song") } };
        QVERIFY(paused.registered && playing.registered);

        QVERIFY(QTest::qWaitFor([] { return text(current().app) == QLatin1String("Playing one"); }, 5000));
        QCOMPARE(text(current().title), QStringLiteral("Playing song"));

        // Once it pauses too, the reader stays with it.
        playing.player->status = QStringLiteral("Paused");
        QTest::qWait(1200);
        QCOMPARE(text(current().app), QStringLiteral("Playing one"));
        QCOMPARE(current().status, 2);
    }

    void playerGone()
    {
        QVERIFY(QTest::qWaitFor([] { return !current().active; }, 5000));
    }

    void cleanupTestCase()
    {
        SystemMedia::shutdown();
    }
};

QTEST_GUILESS_MAIN(tst_mpris)
#include "tst_mpris.moc"
