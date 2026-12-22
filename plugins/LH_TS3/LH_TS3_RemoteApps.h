/**
  \file     LH_TS3_RemoteApps.h
  \legalese
    Copyright (c) 2026 The LCDHost Revival contributors

    Permission is hereby granted, free of charge, to any person obtaining a copy
    of this software and associated documentation files (the "Software"), to deal
    in the Software without restriction, including without limitation the rights
    to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
    copies of the Software, and to permit persons to whom the Software is
    furnished to do so, subject to the following conditions:

    The above copyright notice and this permission notice shall be included in
    all copies or substantial portions of the Software.

    THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
    IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
    FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
    AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
    LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
    OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN
    THE SOFTWARE.

  */

#ifndef LH_TS3_REMOTEAPPS_H
#define LH_TS3_REMOTEAPPS_H

#include <QAbstractSocket>
#include <QHash>
#include <QJsonObject>
#include <QObject>
#include <QString>
#include <QTimer>

class QWebSocket;

// Client of the Remote Apps API of TeamSpeak 5 and 6: JSON messages over a
// WebSocket on 127.0.0.1 (port 5899 by default). The first time, TeamSpeak
// asks the user to allow LCDHost, then returns an API key to send on the
// next connections. "docs/Remote Apps.md" in the TeamSpeak client documents
// the connection (alpha, subject to change); the events are not documented
// there: their format comes from open source programs that use them.
class TsRemoteApps : public QObject
{
    Q_OBJECT

public:
    enum State {
        Off,        // TeamSpeak 5 or 6 is not running (or not reachable)
        Waiting,    // connected, waiting for the user to allow LCDHost
        Ready,      // allowed: server() follows the client
        Denied      // TeamSpeak closed the connection without allowing LCDHost
    };

    struct Client
    {
        int channelId = 0;
        QString nickname;
        bool inputMuted = false;
        bool outputMuted = false;
        bool inputHardware = true;
        bool outputHardware = true;
        bool talking = false;
    };

    // A server the client is connected to (a server tab).
    struct Server
    {
        int myClientId = -1;
        QHash<int, QString> channels;   // id -> name
        QHash<int, Client> clients;     // id -> client
    };

    // version: sent to TeamSpeak, which shows it with the name of LCDHost.
    explicit TsRemoteApps(const QString &version, QObject *parent = nullptr);

    // Connects now, then every retryMs while TeamSpeak is not reachable.
    void start(const QString &apiKey, quint16 port = 5899, int retryMs = 5000);
    // After Denied: asks the user again.
    void askAgain();

    State state() const { return state_; }
    // The server tab in use in the client, or nullptr when it is on none.
    const Server *server() const;

signals:
    void stateChanged();
    void serverChanged();
    // The API key to store and give to start() next time; empty to forget it.
    void apiKeyChanged(const QString &apiKey);

private:
    void connectNow();
    void opened();
    void socketStateChanged(QAbstractSocket::SocketState socketState);
    void received(const QString &message);
    void handleAuth(const QJsonObject &payload, const QJsonObject &status);
    bool handleEvent(const QString &type, const QJsonObject &payload);
    void loadServer(const QJsonObject &connection);
    void pickServer();
    void setState(State state);

    QWebSocket *socket_;
    QTimer retry_;
    QString version_;
    QString apiKey_;
    QString sentKey_;       // the key sent on the current connection
    quint16 port_ = 5899;
    State state_ = Off;
    bool attempt_ = false;  // a connection is open or being opened
    bool opened_ = false;   // the current attempt reached TeamSpeak
    bool replied_ = false;  // TeamSpeak allowed LCDHost on this connection
    bool probing_ = false;  // Denied: only checks that TeamSpeak still runs
    QHash<int, Server> servers_;
    int current_ = 0;
};

#endif // LH_TS3_REMOTEAPPS_H
