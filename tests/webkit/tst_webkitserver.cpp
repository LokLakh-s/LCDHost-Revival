/*
  Copyright (c) 2026 The LCDHost Revival contributors

  This file is part of LCDHost.

  LCDHost is free software: you can redistribute it and/or modify
  it under the terms of the GNU General Public License as published by
  the Free Software Foundation, either version 3 of the License, or
  (at your option) any later version.

  LCDHost is distributed in the hope that it will be useful,
  but WITHOUT ANY WARRANTY; without even the implied warranty of
  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
  GNU General Public License for more details.

  You should have received a copy of the GNU General Public License
  along with LCDHost.  If not, see <http://www.gnu.org/licenses/>.
*/

#include <QtTest>
#include <QImage>
#include <QLocalSocket>
#include <QProcess>
#include <QTemporaryDir>

#include "WebKitCommand.h"

// Talks to WebKitServer like the WebKit plugin does: a command, then the
// rendered frames it sends back.
class TestWebKitServer : public QObject
{
    Q_OBJECT

    QProcess server_;
    QTemporaryDir dir_;

    // Waits for a frame whose centre matches the colour, and returns the
    // last centre pixel seen.
    QRgb waitForCentre(QLocalSocket &sock, bool (*match)(QRgb), int timeoutMs);

private slots:
    void initTestCase();
    void cleanupTestCase();
    void htmlWithRelativeImage();
    void url();
};

static bool isRed(QRgb c) { return qRed(c) > 200 && qGreen(c) < 60 && qBlue(c) < 60; }
static bool isGreen(QRgb c) { return qGreen(c) > 100 && qRed(c) < 60 && qBlue(c) < 60; }

static QString colour(QRgb c)
{
    return QString("rgba(%1,%2,%3,%4)").arg(qRed(c)).arg(qGreen(c)).arg(qBlue(c)).arg(qAlpha(c));
}

void TestWebKitServer::initTestCase()
{
    const QString program = qEnvironmentVariable("LH_WEBKITSERVER");
    if (program.isEmpty())
        QSKIP("set LH_WEBKITSERVER to the WebKitServer executable");
    QVERIFY(dir_.isValid());

    QProcessEnvironment env = QProcessEnvironment::systemEnvironment();
    env.insert("QT_QPA_PLATFORM", "offscreen");
    // CI machines refuse the user namespaces of the Chromium sandbox.
    env.insert("QTWEBENGINE_DISABLE_SANDBOX", "1");
    env.insert("QTWEBENGINE_CHROMIUM_FLAGS", "--disable-gpu");
    server_.setProcessEnvironment(env);
    server_.setProcessChannelMode(QProcess::ForwardedChannels);
    server_.start(program, {"--hidden"});
    QVERIFY2(server_.waitForStarted(10000), qPrintable(server_.errorString()));

    QImage red(64, 32, QImage::Format_RGB32);
    red.fill(Qt::red);
    QVERIFY(red.save(dir_.filePath("red.png")));
    QFile page(dir_.filePath("page.html"));
    QVERIFY(page.open(QIODevice::WriteOnly));
    page.write("<html><body style=\"margin:0;background:#00c000\"></body></html>");
}

void TestWebKitServer::cleanupTestCase()
{
    if (server_.state() != QProcess::NotRunning)
    {
        server_.kill();
        server_.waitForFinished(5000);
    }
}

QRgb TestWebKitServer::waitForCentre(QLocalSocket &sock, bool (*match)(QRgb), int timeoutMs)
{
    QElapsedTimer timer;
    timer.start();
    QRgb last = 0;
    QByteArray buffer;
    while (timer.elapsed() < timeoutMs)
    {
        if (sock.waitForReadyRead(500))
            buffer += sock.readAll();
        while (buffer.size() >= int(sizeof(WebKitData)))
        {
            WebKitData data;
            memcpy(&data, buffer.constData(), sizeof(data));
            if (buffer.size() < int(sizeof(data)) + data.bytecount)
                break;
            if (data.bytecount > 0 && data.w > 0 && data.h > 0)
            {
                const QImage image(reinterpret_cast<const uchar *>(buffer.constData()) + sizeof(data),
                                   data.w, data.h, QImage::Format_ARGB32_Premultiplied);
                last = image.pixel(data.w / 2, data.h / 2);
                if (match(last))
                    return last;
            }
            buffer.remove(0, int(sizeof(data)) + data.bytecount);
        }
    }
    return last;
}

static bool connectToServer(QLocalSocket &sock)
{
    for (int i = 0; i < 100; ++i)
    {
        sock.connectToServer("LCDHost_WebKitServer");
        if (sock.waitForConnected(200))
            return true;
        QTest::qWait(200);
    }
    return false;
}

// HTML with an image given relative to the base URL, as layouts do: the
// image must be found and the page drawn although the server is hidden.
void TestWebKitServer::htmlWithRelativeImage()
{
    QLocalSocket sock;
    QVERIFY2(connectToServer(sock), "WebKitServer is not listening");
    const QString html = "<html><body style=\"margin:0;background:#0000ff\">"
                         "<img src=\"red.png\" style=\"display:block;width:64px;height:32px\"></body></html>";
    QVERIFY(WebKitCommand('H', QSize(64, 32), QUrl::fromLocalFile(dir_.path() + "/"), html).write(&sock));
    const QRgb centre = waitForCentre(sock, isRed, 60000);
    QVERIFY2(isRed(centre), qPrintable("centre pixel is " + colour(centre) + ", expected red"));
}

void TestWebKitServer::url()
{
    QLocalSocket sock;
    QVERIFY2(connectToServer(sock), "WebKitServer is not listening");
    QVERIFY(WebKitCommand('U', QSize(48, 48), QUrl::fromLocalFile(dir_.filePath("page.html"))).write(&sock));
    const QRgb centre = waitForCentre(sock, isGreen, 60000);
    QVERIFY2(isGreen(centre), qPrintable("centre pixel is " + colour(centre) + ", expected green"));
}

QTEST_GUILESS_MAIN(TestWebKitServer)
#include "tst_webkitserver.moc"
