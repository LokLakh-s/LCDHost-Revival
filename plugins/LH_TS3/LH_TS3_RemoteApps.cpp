/**
  \file     LH_TS3_RemoteApps.cpp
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

#include "LH_TS3_RemoteApps.h"

#include <QDebug>
#include <QJsonArray>
#include <QJsonDocument>
#include <QUrl>
#include <QWebSocket>

namespace {

// Only the letters a-z and dots are allowed in an identifier.
const char identifier[] = "io.github.loklakhs.lcdhost";

// Ids are numbers, but some come as strings (such as the keys of subChannels).
int idOf(const QJsonValue &value)
{
    if (value.isString())
        return value.toString().toInt();
    return value.toInt();
}

bool isSet(const QJsonValue &value)
{
    if (value.isBool())
        return value.toBool();
    if (value.isDouble())
        return value.toDouble() != 0;
    return value.toString() == QLatin1String("true") || value.toString() == QLatin1String("1");
}

// Reads a flag only when the properties have it: events can carry some only.
void readFlag(const QJsonObject &properties, const QString &name, bool &flag)
{
    const QJsonValue value = properties.value(name);
    if (!value.isUndefined() && !value.isNull())
        flag = isSet(value);
}

void readProperties(TsRemoteApps::Client &client, const QJsonObject &properties)
{
    if (properties.contains(QLatin1String("nickname")))
        client.nickname = properties.value(QLatin1String("nickname")).toString();
    readFlag(properties, QStringLiteral("inputMuted"), client.inputMuted);
    readFlag(properties, QStringLiteral("outputMuted"), client.outputMuted);
    readFlag(properties, QStringLiteral("inputHardware"), client.inputHardware);
    readFlag(properties, QStringLiteral("outputHardware"), client.outputHardware);
}

// {rootChannels: [channel...], subChannels: {"<parent id>": [channel...]}}
void loadChannels(TsRemoteApps::Server &server, const QJsonObject &infos)
{
    const auto add = [&server](const QJsonValue &value) {
        const QJsonObject channel = value.toObject();
        server.channels.insert(idOf(channel.value(QLatin1String("id"))),
                               channel.value(QLatin1String("properties")).toObject()
                                   .value(QLatin1String("name")).toString());
    };
    for (const QJsonValue &value : infos.value(QLatin1String("rootChannels")).toArray())
        add(value);
    const QJsonObject sub = infos.value(QLatin1String("subChannels")).toObject();
    for (auto it = sub.begin(); it != sub.end(); ++it)
        for (const QJsonValue &value : it.value().toArray())
            add(value);
}

} // namespace

TsRemoteApps::TsRemoteApps(const QString &version, QObject *parent)
    : QObject(parent), socket_(new QWebSocket(QString(), QWebSocketProtocol::VersionLatest, this)),
      version_(version)
{
    connect(socket_, &QWebSocket::connected, this, &TsRemoteApps::opened);
    connect(socket_, &QWebSocket::stateChanged, this, &TsRemoteApps::socketStateChanged);
    // A connection that fails at once may not report a change of state.
    connect(socket_, &QWebSocket::errorOccurred, this, [this] {
        if (socket_->state() == QAbstractSocket::UnconnectedState)
            socketStateChanged(QAbstractSocket::UnconnectedState);
    });
    connect(socket_, &QWebSocket::textMessageReceived, this, &TsRemoteApps::received);
    connect(&retry_, &QTimer::timeout, this, &TsRemoteApps::connectNow);
}

void TsRemoteApps::start(const QString &apiKey, quint16 port, int retryMs)
{
    apiKey_ = apiKey;
    port_ = port;
    retry_.start(retryMs);
    connectNow();
}

void TsRemoteApps::askAgain()
{
    if (state_ != Denied)
        return;
    setState(Off);
    connectNow();
}

const TsRemoteApps::Server *TsRemoteApps::server() const
{
    if (state_ != Ready)
        return nullptr;
    const auto it = servers_.constFind(current_);
    return it == servers_.constEnd() ? nullptr : &it.value();
}

void TsRemoteApps::connectNow()
{
    if (attempt_ || state_ == Waiting || state_ == Ready)
        return;
    attempt_ = true;
    opened_ = false;
    replied_ = false;
    probing_ = (state_ == Denied);
    socket_->open(QUrl(QStringLiteral("ws://127.0.0.1:%1").arg(port_)));
}

void TsRemoteApps::opened()
{
    opened_ = true;
    if (probing_)
    {
        // TeamSpeak still runs: do not ask the user again.
        socket_->close();
        return;
    }
    sentKey_ = apiKey_;
    const QJsonObject auth{
        {QStringLiteral("type"), QStringLiteral("auth")},
        {QStringLiteral("payload"), QJsonObject{
             {QStringLiteral("identifier"), QLatin1String(identifier)},
             {QStringLiteral("version"), version_},
             {QStringLiteral("name"), QStringLiteral("LCDHost")},
             {QStringLiteral("description"),
              QStringLiteral("Shows who is speaking, your channel and your microphone and speaker status on your LCD.")},
             {QStringLiteral("content"), QJsonObject{{QStringLiteral("apiKey"), sentKey_}}}}}};
    socket_->sendTextMessage(QString::fromUtf8(QJsonDocument(auth).toJson(QJsonDocument::Compact)));
    setState(Waiting);
}

void TsRemoteApps::socketStateChanged(QAbstractSocket::SocketState socketState)
{
    if (socketState != QAbstractSocket::UnconnectedState || !attempt_)
        return;
    attempt_ = false;
    const bool hadServers = !servers_.isEmpty();
    servers_.clear();
    current_ = 0;

    if (probing_)
    {
        // Denied stays until TeamSpeak stops: it asks again when restarted.
        if (!opened_)
            setState(Off);
    }
    else if (!opened_ || replied_)
        setState(Off);          // not running, or closed after allowing LCDHost
    else if (!sentKey_.isEmpty())
    {
        // Closed before accepting the stored key: the user revoked it. Forget
        // it; the next connection asks the user again.
        if (apiKey_ == sentKey_)
        {
            apiKey_.clear();
            emit apiKeyChanged(QString());
        }
        setState(Off);
    }
    else
        setState(Denied);       // the user did not allow LCDHost

    if (hadServers)
        emit serverChanged();
}

void TsRemoteApps::received(const QString &message)
{
    const QJsonObject json = QJsonDocument::fromJson(message.toUtf8()).object();
    const QString type = json.value(QLatin1String("type")).toString();
    const QJsonObject payload = json.value(QLatin1String("payload")).toObject();
    if (type == QLatin1String("auth"))
    {
        handleAuth(payload, json.value(QLatin1String("status")).toObject());
        return;
    }
    if (state_ == Ready && handleEvent(type, payload))
        emit serverChanged();
}

void TsRemoteApps::handleAuth(const QJsonObject &payload, const QJsonObject &status)
{
    if (status.value(QLatin1String("code")).toInt() != 0)
    {
        // Refused: handled like a connection closed without allowing LCDHost.
        qWarning() << "LH_TS3: TeamSpeak refused LCDHost:"
                   << status.value(QLatin1String("message")).toString();
        socket_->close();
        return;
    }
    replied_ = true;
    const QString key = payload.value(QLatin1String("apiKey")).toString();
    if (!key.isEmpty() && key != apiKey_)
    {
        apiKey_ = key;
        emit apiKeyChanged(apiKey_);
    }
    servers_.clear();
    for (const QJsonValue &value : payload.value(QLatin1String("connections")).toArray())
        loadServer(value.toObject());
    current_ = idOf(payload.value(QLatin1String("currentConnectionId")));
    pickServer();
    setState(Ready);
    emit serverChanged();
}

void TsRemoteApps::loadServer(const QJsonObject &connection)
{
    Server &server = servers_[idOf(connection.value(QLatin1String("id")))];
    server = Server();
    server.myClientId = idOf(connection.value(QLatin1String("clientId")));
    loadChannels(server, connection.value(QLatin1String("channelInfos")).toObject());
    for (const QJsonValue &value : connection.value(QLatin1String("clientInfos")).toArray())
    {
        const QJsonObject info = value.toObject();
        const QJsonObject properties = info.value(QLatin1String("properties")).toObject();
        Client &client = server.clients[idOf(info.value(QLatin1String("id")))];
        client.channelId = idOf(info.value(QLatin1String("channelId")));
        readProperties(client, properties);
        readFlag(properties, QStringLiteral("flagTalking"), client.talking);
    }
}

// Keeps the server tab in use, or takes the first one.
void TsRemoteApps::pickServer()
{
    if (servers_.contains(current_))
        return;
    current_ = 0;
    bool first = true;
    for (auto it = servers_.constBegin(); it != servers_.constEnd(); ++it)
        if (first || it.key() < current_)
        {
            current_ = it.key();
            first = false;
        }
}

// Returns true when the event changed a server.
bool TsRemoteApps::handleEvent(const QString &type, const QJsonObject &payload)
{
    const int connectionId = idOf(payload.value(QLatin1String("connectionId")));
    const auto found = servers_.find(connectionId);

    if (type == QLatin1String("connectStatusChanged"))
    {
        const int status = payload.value(QLatin1String("status")).toInt();
        if (status == 0)
        {
            // Disconnected from this server.
            if (found == servers_.end())
                return false;
            servers_.erase(found);
            pickServer();
            return true;
        }
        if (status == 4)
        {
            // Connected: the new server tab is the one in use. Its channels
            // and clients come in other events.
            servers_[connectionId].myClientId =
                    idOf(payload.value(QLatin1String("info")).toObject().value(QLatin1String("clientId")));
            current_ = connectionId;
            return true;
        }
        return false;   // the steps of connecting
    }
    if (type == QLatin1String("channels"))
    {
        loadChannels(servers_[connectionId], payload.value(QLatin1String("info")).toObject());
        pickServer();
        return true;
    }
    if (type == QLatin1String("clientMoved"))
    {
        const int clientId = idOf(payload.value(QLatin1String("clientId")));
        const int channelId = idOf(payload.value(QLatin1String("newChannelId")));
        // Visibility 2: the client left the view (left the server).
        if (channelId == 0 || payload.value(QLatin1String("visibility")).toInt() == 2)
            return found != servers_.end() && found->clients.remove(clientId);
        Server &server = servers_[connectionId];
        Client &client = server.clients[clientId];
        client.channelId = channelId;
        readProperties(client, payload.value(QLatin1String("properties")).toObject());
        pickServer();
        return true;
    }
    if (found == servers_.end())
        return false;
    Server &server = found.value();

    if (type == QLatin1String("channelCreated"))
    {
        server.channels.insert(idOf(payload.value(QLatin1String("channelId"))),
                               payload.value(QLatin1String("properties")).toObject()
                                   .value(QLatin1String("name")).toString());
        return true;
    }
    if (type == QLatin1String("clientPropertiesUpdated") || type == QLatin1String("talkStatusChanged"))
    {
        const auto client = server.clients.find(idOf(payload.value(QLatin1String("clientId"))));
        if (client == server.clients.end())
            return false;
        if (type == QLatin1String("talkStatusChanged"))
            // 1: talking; 2: talking with the microphone deactivated, not heard.
            client->talking = (payload.value(QLatin1String("status")).toInt() == 1);
        else
            readProperties(client.value(), payload.value(QLatin1String("properties")).toObject());
        return true;
    }
    if (type == QLatin1String("clientSelfPropertyUpdated"))
    {
        const QString flag = payload.value(QLatin1String("flag")).toString();
        const QJsonValue newValue = payload.value(QLatin1String("newValue"));
        // The capture device follows the server tab in use.
        if (flag == QLatin1String("inputHardware") && (newValue.isUndefined() || isSet(newValue)))
            current_ = connectionId;
        const auto me = server.clients.find(server.myClientId);
        if (me != server.clients.end() && !newValue.isUndefined())
            readProperties(me.value(), QJsonObject{{flag, newValue}});
        return true;
    }
    return false;
}

void TsRemoteApps::setState(State state)
{
    if (state_ == state)
        return;
    state_ = state;
    emit stateChanged();
}
