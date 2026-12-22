// The protocol of the USB Display plugin (TuringScreen), against a fake
// screen at the other end of a pseudo-terminal. Linux only.
#include <QSignalSpy>
#include <QTest>

#include "TuringScreen.h"

#include <fcntl.h>
#include <stdlib.h>
#include <unistd.h>

namespace {

// The screen's side of a pseudo-terminal; TuringScreen opens the other.
class FakeScreen
{
public:
    int master = -1;
    QString port;
    QByteArray received;

    bool open()
    {
        master = posix_openpt(O_RDWR | O_NOCTTY);
        if (master < 0 || grantpt(master) != 0 || unlockpt(master) != 0)
            return false;
        port = QString::fromLocal8Bit(ptsname(master));
        return fcntl(master, F_SETFL, O_NONBLOCK) == 0;
    }

    ~FakeScreen()
    {
        if (master >= 0)
            ::close(master);
    }

    // Reads what TuringScreen sent; returns the size received so far.
    qsizetype read()
    {
        char buffer[65536];
        ssize_t n;
        while ((n = ::read(master, buffer, sizeof(buffer))) > 0)
            received.append(buffer, n);
        return received.size();
    }

    void write(const QByteArray &data)
    {
        QCOMPARE(::write(master, data.constData(), size_t(data.size())), ssize_t(data.size()));
    }

    // Takes the first size bytes received.
    QByteArray take(qsizetype size)
    {
        const QByteArray data = received.left(size);
        received.remove(0, size);
        return data;
    }
};

QByteArray bytes(std::initializer_list<int> values)
{
    QByteArray data;
    for (int value : values)
        data.append(char(value));
    return data;
}

QImage filled(const QSize &size, QColor color)
{
    QImage image(size, QImage::Format_ARGB32_Premultiplied);
    image.fill(color);
    return image;
}

} // namespace

class TestTuringScreen : public QObject
{
    Q_OBJECT

private slots:
    void commands();
    void pixels();
    void changedArea();
    void clone();
    void turingAnswersNothing();
    void missingPort();
};

void TestTuringScreen::commands()
{
    // Four 10-bit coordinates, then the command.
    QCOMPARE(TuringScreen::command(TuringScreen::DisplayBitmap, 0, 0, 319, 479), bytes({0x00, 0x00, 0x04, 0xFD, 0xDF, 0xC5}));
    QCOMPARE(TuringScreen::command(TuringScreen::SetBrightness, 127), bytes({0x1F, 0xC0, 0x00, 0x00, 0x00, 0x6E}));
    QCOMPARE(TuringScreen::command(TuringScreen::DisplayBitmap, 5, 17, 6, 18), bytes({0x01, 0x41, 0x10, 0x18, 0x12, 0xC5}));
    QCOMPARE(TuringScreen::command(TuringScreen::ScreenOff), bytes({0, 0, 0, 0, 0, 108}));
}

void TestTuringScreen::pixels()
{
    QImage image(4, 2, QImage::Format_RGB32);
    image.setPixel(0, 0, qRgb(255, 0, 0));
    image.setPixel(1, 0, qRgb(0, 255, 0));
    image.setPixel(2, 0, qRgb(0, 0, 255));
    image.setPixel(3, 0, qRgb(255, 255, 255));
    image.setPixel(0, 1, qRgb(0, 0, 0));
    image.setPixel(1, 1, qRgb(8, 4, 8));
    image.setPixel(2, 1, qRgb(0, 0, 0));
    image.setPixel(3, 1, qRgb(0, 0, 0));
    // RGB565, little-endian, row by row.
    QCOMPARE(TuringScreen::rgb565(image, image.rect()),
             bytes({0x00, 0xF8, 0xE0, 0x07, 0x1F, 0x00, 0xFF, 0xFF,
                    0x00, 0x00, 0x21, 0x08, 0x00, 0x00, 0x00, 0x00}));
    QCOMPARE(TuringScreen::rgb565(image, QRect(1, 0, 2, 2)), bytes({0xE0, 0x07, 0x1F, 0x00, 0x21, 0x08, 0x00, 0x00}));
}

void TestTuringScreen::changedArea()
{
    QImage a(50, 40, QImage::Format_RGB32);
    a.fill(Qt::black);
    QImage b = a;
    QVERIFY(TuringScreen::changed(a, b).isEmpty());
    b.setPixel(10, 20, qRgb(1, 2, 3));
    b.setPixel(30, 5, qRgb(1, 2, 3));
    QCOMPARE(TuringScreen::changed(a, b), QRect(QPoint(10, 5), QPoint(30, 20)));
    QCOMPARE(TuringScreen::changed(QImage(), b), b.rect());
    QCOMPARE(TuringScreen::changed(a.copy(0, 0, 10, 10), b), b.rect());
}

// A UsbMonitor 5": answers the hello, then gets the screen on, the
// brightness, the orientation, a full frame and then only what changes.
void TestTuringScreen::clone()
{
    FakeScreen fake;
    QVERIFY(fake.open());
    TuringScreen screen;
    QSignalSpy ready(&screen, &TuringScreen::ready);
    QSignalSpy failed(&screen, &TuringScreen::failed);
    screen.open(fake.port, TuringScreen::Landscape, 50);
    QVERIFY2(failed.isEmpty(), failed.isEmpty() ? "" : qPrintable(failed.first().first().toString()));

    QTRY_COMPARE(fake.read(), 6);
    QCOMPARE(fake.take(6), QByteArray(6, char(TuringScreen::Hello)));
    fake.write(QByteArray(6, '\x02'));
    QTRY_COMPARE(ready.count(), 1);
    QCOMPARE(screen.model(), QStringLiteral("UsbMonitor 5\""));
    QCOMPARE(screen.size(), QSize(800, 480));

    QTRY_COMPARE(fake.read(), 6 + 6 + 16);
    QCOMPARE(fake.take(6), TuringScreen::command(TuringScreen::ScreenOn));
    QCOMPARE(fake.take(6), TuringScreen::command(TuringScreen::SetBrightness, 128));
    QCOMPARE(fake.take(16), TuringScreen::command(TuringScreen::SetOrientation) +
                                bytes({102, 0x03, 0x20, 0x01, 0xE0, 0, 0, 0, 0, 0}));

    // The first frame in full; the next one, given while the port is busy,
    // only where it differs.
    const QImage red = filled(QSize(800, 480), Qt::red);
    QImage changed = red;
    changed.setPixelColor(10, 20, Qt::blue);
    screen.showFrame(red);
    screen.showFrame(changed);
    const qsizetype full = 6 + 800 * 480 * 2;
    QTRY_VERIFY(fake.read() >= full + 6 + 2);
    QCOMPARE(fake.take(6), TuringScreen::command(TuringScreen::DisplayBitmap, 0, 0, 799, 479));
    const QByteArray pixels = fake.take(800 * 480 * 2);
    QCOMPARE(pixels.left(4), bytes({0x00, 0xF8, 0x00, 0xF8}));
    QCOMPARE(pixels.count(bytes({0x00, 0xF8})), 800 * 480);
    QCOMPARE(fake.take(8), TuringScreen::command(TuringScreen::DisplayBitmap, 10, 20, 10, 20) + bytes({0x1F, 0x00}));

    // The same frame again sends nothing.
    screen.showFrame(changed);
    QTest::qWait(100);
    QCOMPARE(fake.read(), 0);

    // Another orientation: the next frame is sent in full.
    screen.setOrientation(TuringScreen::Portrait);
    QCOMPARE(screen.size(), QSize(480, 800));
    QTRY_COMPARE(fake.read(), 16);
    QCOMPARE(fake.take(16), TuringScreen::command(TuringScreen::SetOrientation) +
                                bytes({100, 0x01, 0xE0, 0x03, 0x20, 0, 0, 0, 0, 0}));
    screen.showFrame(filled(QSize(480, 800), Qt::black));
    QTRY_COMPARE(fake.read(), 6 + 480 * 800 * 2);
    QCOMPARE(fake.take(6), TuringScreen::command(TuringScreen::DisplayBitmap, 0, 0, 479, 799));
    fake.take(480 * 800 * 2);

    // Closing turns the screen off.
    screen.close();
    QTRY_COMPARE(fake.read(), 6);
    QCOMPARE(fake.take(6), TuringScreen::command(TuringScreen::ScreenOff));
    QVERIFY(failed.isEmpty());
}

// The Turing 3.5" does not answer the hello.
void TestTuringScreen::turingAnswersNothing()
{
    FakeScreen fake;
    QVERIFY(fake.open());
    TuringScreen screen;
    QSignalSpy ready(&screen, &TuringScreen::ready);
    screen.open(fake.port, TuringScreen::Landscape, 100);
    QTest::qWait(TuringScreen::helloTimeoutMs / 2);
    QCOMPARE(ready.count(), 0);
    QTRY_COMPARE(ready.count(), 1);
    QCOMPARE(screen.model(), QStringLiteral("Turing Smart Screen 3.5\""));
    QCOMPARE(screen.size(), QSize(480, 320));
    QTRY_COMPARE(fake.read(), 6 + 6 + 6 + 16);
    fake.take(12);
    QCOMPARE(fake.take(6), TuringScreen::command(TuringScreen::SetBrightness, 0));
}

void TestTuringScreen::missingPort()
{
    TuringScreen screen;
    QSignalSpy failed(&screen, &TuringScreen::failed);
    screen.open(QStringLiteral("/dev/lh-no-such-port"), TuringScreen::Landscape, 50);
    QTRY_COMPARE(failed.count(), 1);
    QTest::qWait(100);
    QCOMPARE(failed.count(), 1);
    QVERIFY(!screen.isReady());
}

QTEST_GUILESS_MAIN(TestTuringScreen)
#include "tst_turingscreen.moc"
