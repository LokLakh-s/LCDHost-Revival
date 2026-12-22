// The web server of the Network Display plugin, through real connections on
// 127.0.0.1.
#include <QDeadlineTimer>
#include <QImage>
#include <QPointer>
#include <QRegularExpression>
#include <QTcpSocket>
#include <QTest>

#include "NetworkDisplayServer.h"

namespace {

const QString code = QStringLiteral("abcdefghjk");

struct Response
{
    QByteArray status;      // "200 OK"
    QByteArray headers;
    QByteArray body;

    QByteArray header(const QByteArray &name) const
    {
        for (const QByteArray &line : headers.split('\n'))
            if (line.toLower().startsWith(name.toLower() + ':'))
                return line.mid(name.size() + 1).trimmed();
        return QByteArray();
    }
};

Response parse(const QByteArray &data)
{
    Response response;
    const qsizetype end = data.indexOf("\r\n\r\n");
    const QByteArray head = end < 0 ? data : data.left(end);
    response.body = end < 0 ? QByteArray() : data.mid(end + 4);
    const qsizetype eol = head.indexOf("\r\n");
    response.status = (eol < 0 ? head : head.left(eol)).mid(QByteArrayLiteral("HTTP/1.1 ").size());
    response.headers = eol < 0 ? QByteArray() : head.mid(eol + 2);
    return response;
}

void waitConnected(QTcpSocket &socket, quint16 port)
{
    socket.connectToHost(QHostAddress::LocalHost, port);
    QTRY_COMPARE(socket.state(), QAbstractSocket::ConnectedState);
}

// Sends a request and reads the reply until the server closes the connection.
Response fetch(quint16 port, const QByteArray &request)
{
    QTcpSocket socket;
    waitConnected(socket, port);
    socket.write(request);
    QByteArray data;
    QDeadlineTimer deadline(5000);
    while (socket.state() != QAbstractSocket::UnconnectedState && !deadline.hasExpired())
    {
        QTest::qWait(10);
        data += socket.readAll();
    }
    data += socket.readAll();
    return parse(data);
}

Response get(quint16 port, const QByteArray &target, const QByteArray &method = "GET")
{
    return fetch(port, method + ' ' + target + " HTTP/1.1\r\nHost: localhost\r\n\r\n");
}

// The image of the last part of an MJPEG stream, once received in full.
QByteArray lastPart(const QByteArray &data)
{
    const qsizetype part = data.lastIndexOf("--lcdhostframe\r\n");
    if (part < 0)
        return QByteArray();
    const qsizetype start = data.indexOf("\r\n\r\n", part);
    if (start < 0)
        return QByteArray();
    const Response headers = parse("HTTP/1.1 200 OK\r\n" + data.mid(part, start - part + 4).split('\n').mid(1).join('\n'));
    const int length = headers.header("Content-Length").toInt();
    if (length <= 0 || data.size() < start + 4 + length + 2)
        return QByteArray();
    return data.mid(start + 4, length);
}

QImage filled(const QSize &size, QColor color)
{
    QImage image(size, QImage::Format_ARGB32_Premultiplied);
    image.fill(color);
    return image;
}

} // namespace

class TestNetworkDisplay : public QObject
{
    Q_OBJECT

    NetworkDisplayServer *server_ = nullptr;
    quint16 port_ = 0;

private slots:
    void init();
    void cleanup();
    void newCodes();
    void needsTheCode();
    void page();
    void frames();
    void stream();
    void refusesOtherRequests();
    void limitsConnections();
    void dropsSlowRequests();
};

void TestNetworkDisplay::init()
{
    server_ = new NetworkDisplayServer;
    server_->setCode(code);
    QVERIFY(server_->listen(0, QHostAddress::LocalHost));
    port_ = server_->port();
}

void TestNetworkDisplay::cleanup()
{
    delete server_;
    server_ = nullptr;
}

void TestNetworkDisplay::newCodes()
{
    const QString a = NetworkDisplayServer::newCode();
    const QString b = NetworkDisplayServer::newCode();
    QVERIFY(QRegularExpression("^[a-z2-9]{10}$").match(a).hasMatch());
    QVERIFY(a != b);
}

void TestNetworkDisplay::needsTheCode()
{
    QCOMPARE(get(port_, "/").status, QByteArray("403 Forbidden"));
    QCOMPARE(get(port_, "/?code=abcdefghjx").status, QByteArray("403 Forbidden"));
    QCOMPARE(get(port_, "/?code=abcdefghj").status, QByteArray("403 Forbidden"));
    QCOMPARE(get(port_, "/frame.png?code=").status, QByteArray("403 Forbidden"));
    QCOMPARE(get(port_, "/stream.mjpg").status, QByteArray("403 Forbidden"));
    const Response head = get(port_, "/frame.jpg", "HEAD");
    QCOMPARE(head.status, QByteArray("403 Forbidden"));
    QVERIFY(head.body.isEmpty());
}

void TestNetworkDisplay::page()
{
    const Response response = get(port_, "/?code=" + code.toLatin1());
    QCOMPARE(response.status, QByteArray("200 OK"));
    QVERIFY(response.header("Content-Type").startsWith("text/html"));
    QVERIFY(response.header("Content-Security-Policy").contains("default-src 'none'"));
    QCOMPARE(response.header("Cache-Control"), QByteArray("no-store"));
    QCOMPARE(response.header("Referrer-Policy"), QByteArray("no-referrer"));
    QVERIFY(response.body.contains("src=\"/stream.mjpg?code=" + code.toLatin1() + "\""));
    QCOMPARE(response.header("Content-Length").toInt(), int(response.body.size()));
}

void TestNetworkDisplay::frames()
{
    QCOMPARE(get(port_, "/frame.png?code=" + code.toLatin1()).status, QByteArray("503 Service Unavailable"));

    // Transparent parts are black.
    QImage frame = filled(QSize(64, 32), Qt::red);
    frame.setPixelColor(0, 0, Qt::transparent);
    server_->setFrame(frame);

    const Response png = get(port_, "/frame.png?code=" + code.toLatin1());
    QCOMPARE(png.status, QByteArray("200 OK"));
    QCOMPARE(png.header("Content-Type"), QByteArray("image/png"));
    QCOMPARE(png.header("Content-Length").toInt(), int(png.body.size()));
    const QImage pngImage = QImage::fromData(png.body, "PNG");
    QCOMPARE(pngImage.size(), QSize(64, 32));
    QCOMPARE(pngImage.pixelColor(10, 10), QColor(Qt::red));
    QCOMPARE(pngImage.pixelColor(0, 0), QColor(Qt::black));

    const Response jpeg = get(port_, "/frame.jpg?code=" + code.toLatin1());
    QCOMPARE(jpeg.status, QByteArray("200 OK"));
    QCOMPARE(jpeg.header("Content-Type"), QByteArray("image/jpeg"));
    const QImage jpegImage = QImage::fromData(jpeg.body, "JPEG");
    QCOMPARE(jpegImage.size(), QSize(64, 32));
    QVERIFY(jpegImage.pixelColor(30, 16).red() > 200);

    const Response head = get(port_, "/frame.png?code=" + code.toLatin1(), "HEAD");
    QCOMPARE(head.status, QByteArray("200 OK"));
    QCOMPARE(head.header("Content-Length").toInt(), int(png.body.size()));
    QVERIFY(head.body.isEmpty());
}

void TestNetworkDisplay::stream()
{
    server_->setFrame(filled(QSize(40, 30), Qt::red));
    QTcpSocket socket;
    waitConnected(socket, port_);
    socket.write("GET /stream.mjpg?code=" + code.toLatin1() + " HTTP/1.1\r\n\r\n");
    QByteArray data;
    const auto parts = [&data] { return data.count("--lcdhostframe\r\n"); };
    QTRY_VERIFY((data += socket.readAll(), parts() == 1 && !lastPart(data).isEmpty()));
    const Response response = parse(data);
    QCOMPARE(response.status, QByteArray("200 OK"));
    QCOMPARE(response.header("Content-Type"), QByteArray("multipart/x-mixed-replace; boundary=lcdhostframe"));

    // Each new frame is sent.
    server_->setFrame(filled(QSize(40, 30), Qt::blue));
    QTRY_VERIFY((data += socket.readAll(), parts() == 2 && !lastPart(data).isEmpty()));
    const QImage image = QImage::fromData(lastPart(data), "JPEG");
    QCOMPARE(image.size(), QSize(40, 30));
    QVERIFY(image.pixelColor(20, 15).blue() > 200);
    QCOMPARE(socket.state(), QAbstractSocket::ConnectedState);
}

void TestNetworkDisplay::refusesOtherRequests()
{
    const QByteArray withCode = "?code=" + code.toLatin1();
    const Response post = get(port_, "/" + withCode, "POST");
    QCOMPARE(post.status, QByteArray("405 Method Not Allowed"));
    QCOMPARE(post.header("Allow"), QByteArray("GET, HEAD"));
    QCOMPARE(get(port_, "/index.html" + withCode).status, QByteArray("404 Not Found"));
    QCOMPARE(get(port_, "/../frame.png" + withCode).status, QByteArray("404 Not Found"));
    QCOMPARE(fetch(port_, "GET /\r\n\r\n").status, QByteArray("400 Bad Request"));
    QCOMPARE(fetch(port_, "nonsense\r\n\r\n").status, QByteArray("400 Bad Request"));
    QCOMPARE(fetch(port_, "GET / HTTP/1.1\r\nX: " + QByteArray(NetworkDisplayServer::maxRequestSize, 'a')).status,
             QByteArray("431 Request Header Fields Too Large"));
}

void TestNetworkDisplay::limitsConnections()
{
    QList<QTcpSocket *> sockets;
    for (int i = 0; i < NetworkDisplayServer::maxConnections; ++i)
    {
        sockets.append(new QTcpSocket(this));
        waitConnected(*sockets.last(), port_);
    }
    QTest::qWait(200);
    for (QTcpSocket *socket : std::as_const(sockets))
        QCOMPARE(socket->state(), QAbstractSocket::ConnectedState);

    // One more is closed at once.
    QTcpSocket extra;
    extra.connectToHost(QHostAddress::LocalHost, port_);
    QTRY_COMPARE_WITH_TIMEOUT(extra.state(), QAbstractSocket::UnconnectedState, 2000);

    // A free place is usable again.
    delete sockets.takeFirst();
    QTest::qWait(200);
    QCOMPARE(get(port_, "/").status, QByteArray("403 Forbidden"));
    qDeleteAll(sockets);
}

void TestNetworkDisplay::dropsSlowRequests()
{
    QTcpSocket socket;
    waitConnected(socket, port_);
    socket.write("GET / HTTP/1.1\r\n");
    QTest::qWait(NetworkDisplayServer::requestTimeoutMs / 2);
    QCOMPARE(socket.state(), QAbstractSocket::ConnectedState);
    QTRY_COMPARE_WITH_TIMEOUT(socket.state(), QAbstractSocket::UnconnectedState,
                              NetworkDisplayServer::requestTimeoutMs);
}

QTEST_GUILESS_MAIN(TestNetworkDisplay)
#include "tst_netdisplay.moc"
