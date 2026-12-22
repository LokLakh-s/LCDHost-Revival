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

#ifndef NETWORKDISPLAYSERVER_H
#define NETWORKDISPLAYSERVER_H

#include <QByteArray>
#include <QHash>
#include <QHostAddress>
#include <QImage>
#include <QList>
#include <QObject>
#include <QString>
#include <QTcpServer>

class QTcpSocket;

// A small HTTP server that shows the image of the network display. Every
// request needs the access code, in "?code=":
//   /             a page that shows the stream, scaled to the screen
//   /stream.mjpg  the frames as they come (MJPEG, as browsers and most
//                 ESP32 display libraries read it)
//   /frame.jpg    the last frame
//   /frame.png
// Only GET and HEAD; every connection closes after its reply.
class NetworkDisplayServer : public QObject
{
    Q_OBJECT

public:
    static const int maxConnections = 16;
    static const int maxRequestSize = 8192;
    static const int requestTimeoutMs = 5000;

    explicit NetworkDisplayServer(QObject *parent = nullptr);

    bool listen(quint16 port, const QHostAddress &address = QHostAddress::Any);
    void close();
    bool isListening() const { return server_.isListening(); }
    quint16 port() const { return server_.serverPort(); }
    QString errorString() const { return server_.errorString(); }

    void setCode(const QString &code) { code_ = code; }
    void setFrame(const QImage &frame);

    // A new random access code: 10 letters and digits, without look-alikes.
    static QString newCode();

private:
    void accept();
    void read(QTcpSocket *socket);
    void handle(QTcpSocket *socket, const QByteArray &request);
    void reply(QTcpSocket *socket, const QByteArray &status, const QByteArray &type,
               const QByteArray &body, bool withBody = true, const QByteArray &headers = QByteArray());
    void startStream(QTcpSocket *socket);
    void sendFrame(QTcpSocket *socket);
    QByteArray encoded(const char *format);

    QTcpServer server_;
    QString code_;
    QImage frame_;
    QHash<QByteArray, QByteArray> encoded_;    // the frame, by format
    QHash<QTcpSocket *, QByteArray> requests_;  // requests being received
    QList<QTcpSocket *> streams_;
};

#endif // NETWORKDISPLAYSERVER_H
