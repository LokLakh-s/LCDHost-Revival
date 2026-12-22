/*
  Copyright (c) 2026 The LCDHost Revival contributors

  This program is free software; you can redistribute it and/or
  modify it under the terms of the GNU General Public License
  as published by the Free Software Foundation; either version 2
  of the License, or (at your option) any later version.

  This program is distributed in the hope that it will be useful,
  but WITHOUT ANY WARRANTY; without even the implied warranty of
  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
  GNU General Public License for more details.

  You should have received a copy of the GNU General Public License
  along with this program; if not, write to the Free Software
  Foundation, Inc., 59 Temple Place - Suite 330, Boston, MA  02111-1307, USA.
*/

#include "NetworkDisplayServer.h"

#include <QBuffer>
#include <QDebug>
#include <QImageWriter>
#include <QPointer>
#include <QRandomGenerator>
#include <QTcpSocket>
#include <QTimer>
#include <QUrl>
#include <QUrlQuery>

namespace {

const QByteArray boundary = QByteArrayLiteral("lcdhostframe");

// The headers of every reply: nothing cached (the code is in the address),
// nothing guessed, the address not given to other sites.
const QByteArray commonHeaders = QByteArrayLiteral(
        "Cache-Control: no-store\r\n"
        "X-Content-Type-Options: nosniff\r\n"
        "Referrer-Policy: no-referrer\r\n"
        "Connection: close\r\n");

// Compares in a time that does not depend on where the codes differ.
bool sameCode(const QString &given, const QString &expected)
{
    const QByteArray a = given.toUtf8();
    const QByteArray b = expected.toUtf8();
    if (b.isEmpty() || a.size() != b.size())
        return false;
    unsigned char diff = 0;
    for (qsizetype i = 0; i < a.size(); ++i)
        diff |= static_cast<unsigned char>(a.at(i) ^ b.at(i));
    return diff == 0;
}

QByteArray page(const QString &code)
{
    const QByteArray query = QUrl::toPercentEncoding(code);
    return QByteArrayLiteral(
            "<!DOCTYPE html>\n"
            "<html><head><meta charset=\"utf-8\">"
            "<meta name=\"viewport\" content=\"width=device-width,initial-scale=1\">"
            "<title>LCDHost</title>"
            "<style>html,body{margin:0;height:100%;background:#000}"
            "img{display:block;width:100%;height:100%;object-fit:contain;image-rendering:pixelated}</style>"
            "</head><body><img src=\"/stream.mjpg?code=") + query + QByteArrayLiteral("\" alt=\"\"></body></html>\n");
}

} // namespace

NetworkDisplayServer::NetworkDisplayServer(QObject *parent) : QObject(parent)
{
    server_.setMaxPendingConnections(maxConnections);
    connect(&server_, &QTcpServer::newConnection, this, &NetworkDisplayServer::accept);
}

bool NetworkDisplayServer::listen(quint16 port, const QHostAddress &address)
{
    close();
    return server_.listen(address, port);
}

void NetworkDisplayServer::close()
{
    server_.close();
    const auto sockets = findChildren<QTcpSocket *>();
    for (QTcpSocket *socket : sockets)
        socket->abort();
    requests_.clear();
    streams_.clear();
}

QString NetworkDisplayServer::newCode()
{
    static const char alphabet[] = "abcdefghjkmnpqrstuvwxyz23456789";
    QString code;
    for (int i = 0; i < 10; ++i)
        code += QLatin1Char(alphabet[QRandomGenerator::system()->bounded(int(sizeof(alphabet) - 1))]);
    return code;
}

void NetworkDisplayServer::setFrame(const QImage &frame)
{
    // No alpha on a screen: transparent parts are black.
    frame_ = frame.convertToFormat(QImage::Format_RGB32);
    encoded_.clear();
    const QList<QTcpSocket *> streams = streams_;
    for (QTcpSocket *socket : streams)
        sendFrame(socket);
}

QByteArray NetworkDisplayServer::encoded(const char *format)
{
    if (frame_.isNull())
        return QByteArray();
    QByteArray &data = encoded_[format];
    if (data.isEmpty())
    {
        QBuffer buffer(&data);
        buffer.open(QIODevice::WriteOnly);
        QImageWriter writer(&buffer, format);
        if (qstrcmp(format, "jpeg") == 0)
            writer.setQuality(90);
        if (!writer.write(frame_))
            qWarning() << "LH_NetworkDisplay: cannot write" << format << writer.errorString();
    }
    return data;
}

void NetworkDisplayServer::accept()
{
    while (QTcpSocket *socket = server_.nextPendingConnection())
    {
        socket->setParent(this);
        connect(socket, &QTcpSocket::disconnected, socket, &QObject::deleteLater);
        connect(socket, &QObject::destroyed, this, [this, socket] {
            requests_.remove(socket);
            streams_.removeOne(socket);
        });
        if (findChildren<QTcpSocket *>().size() > maxConnections)
        {
            socket->abort();
            socket->deleteLater();
            continue;
        }
        requests_.insert(socket, QByteArray());
        connect(socket, &QTcpSocket::readyRead, this, [this, socket] { read(socket); });
        // A request must come in full within requestTimeoutMs.
        QPointer<QTcpSocket> guard(socket);
        QTimer::singleShot(requestTimeoutMs, this, [this, guard] {
            if (guard && requests_.contains(guard.data()))
            {
                requests_.remove(guard.data());
                guard->abort();
            }
        });
    }
}

void NetworkDisplayServer::read(QTcpSocket *socket)
{
    const auto it = requests_.find(socket);
    if (it == requests_.end())
    {
        socket->readAll();      // the request was handled: ignore the rest
        return;
    }
    it.value() += socket->readAll();
    const qsizetype end = it.value().indexOf("\r\n\r\n");
    if (end < 0)
    {
        if (it.value().size() > maxRequestSize)
        {
            requests_.erase(it);
            reply(socket, "431 Request Header Fields Too Large", "text/plain", "Request too large\n");
        }
        return;
    }
    const QByteArray request = it.value().left(end);
    requests_.erase(it);
    handle(socket, request);
}

void NetworkDisplayServer::handle(QTcpSocket *socket, const QByteArray &request)
{
    // "GET /path?query HTTP/1.1", alone when the request has no header
    // (QByteArray::left() of a negative size is empty).
    const qsizetype eol = request.indexOf("\r\n");
    const QList<QByteArray> words = (eol < 0 ? request : request.left(eol)).split(' ');
    if (words.size() != 3 || !words.at(2).startsWith("HTTP/1."))
    {
        reply(socket, "400 Bad Request", "text/plain", "Bad request\n");
        return;
    }
    const QByteArray &method = words.at(0);
    const bool head = (method == "HEAD");
    if (method != "GET" && !head)
    {
        reply(socket, "405 Method Not Allowed", "text/plain", "Method not allowed\n", true,
              QByteArrayLiteral("Allow: GET, HEAD\r\n"));
        return;
    }
    const QUrl url(QString::fromLatin1(words.at(1)));
    const QString path = url.path();
    if (path != QLatin1String("/") && path != QLatin1String("/stream.mjpg") &&
        path != QLatin1String("/frame.jpg") && path != QLatin1String("/frame.png"))
    {
        reply(socket, "404 Not Found", "text/plain", "Not found\n", !head);
        return;
    }
    if (!sameCode(QUrlQuery(url).queryItemValue(QStringLiteral("code"), QUrl::FullyDecoded), code_))
    {
        reply(socket, "403 Forbidden", "text/plain",
              "Add the access code shown in the settings of the Network Display plugin: ?code=...\n", !head);
        return;
    }
    if (path == QLatin1String("/"))
    {
        reply(socket, "200 OK", "text/html; charset=utf-8", page(code_), !head,
              QByteArrayLiteral("Content-Security-Policy: default-src 'none'; img-src 'self'; style-src 'unsafe-inline'\r\n"));
        return;
    }
    if (path == QLatin1String("/stream.mjpg"))
    {
        if (head)
            reply(socket, "200 OK", "multipart/x-mixed-replace; boundary=" + boundary, QByteArray(), false);
        else
            startStream(socket);
        return;
    }
    const bool png = (path == QLatin1String("/frame.png"));
    const QByteArray data = encoded(png ? "png" : "jpeg");
    if (data.isEmpty())
    {
        reply(socket, "503 Service Unavailable", "text/plain", "No image yet: no layout is shown on this display\n", !head);
        return;
    }
    reply(socket, "200 OK", png ? "image/png" : "image/jpeg", data, !head);
}

void NetworkDisplayServer::reply(QTcpSocket *socket, const QByteArray &status, const QByteArray &type,
                                 const QByteArray &body, bool withBody, const QByteArray &headers)
{
    QByteArray response = "HTTP/1.1 " + status + "\r\nContent-Type: " + type + "\r\n" + commonHeaders + headers;
    if (!type.startsWith("multipart/"))
        response += "Content-Length: " + QByteArray::number(body.size()) + "\r\n";
    response += "\r\n";
    if (withBody)
        response += body;
    socket->write(response);
    socket->disconnectFromHost();
}

void NetworkDisplayServer::startStream(QTcpSocket *socket)
{
    socket->write("HTTP/1.1 200 OK\r\nContent-Type: multipart/x-mixed-replace; boundary=" + boundary + "\r\n" +
                  commonHeaders + "\r\n");
    streams_.append(socket);
    sendFrame(socket);
}

void NetworkDisplayServer::sendFrame(QTcpSocket *socket)
{
    const QByteArray jpeg = encoded("jpeg");
    if (jpeg.isEmpty())
        return;
    // A client that does not keep up misses frames instead of piling them up.
    if (socket->bytesToWrite() > 2 * jpeg.size())
        return;
    socket->write("--" + boundary + "\r\nContent-Type: image/jpeg\r\nContent-Length: " +
                  QByteArray::number(jpeg.size()) + "\r\n\r\n" + jpeg + "\r\n");
}
