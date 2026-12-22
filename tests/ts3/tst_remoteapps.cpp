// The TeamSpeak 5 and 6 client of the TS3 plugin (Remote Apps), against a
// fake TeamSpeak: a WebSocket server on 127.0.0.1 that sends the messages
// documented in "docs/Remote Apps.md" of the TeamSpeak client, and events in
// the format that open source Remote Apps programs read.
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QRegularExpression>
#include <QSignalSpy>
#include <QTest>
#include <QWebSocket>
#include <QWebSocketServer>

#include "LH_TS3_RemoteApps.h"

namespace {

const int retryMs = 100;

class FakeTeamSpeak : public QObject
{
public:
    QWebSocketServer server{QStringLiteral("fake TeamSpeak"), QWebSocketServer::NonSecureMode};
    QWebSocket *client = nullptr;
    QList<QJsonObject> received;    // the messages of all connections
    int connections = 0;

    FakeTeamSpeak()
    {
        connect(&server, &QWebSocketServer::newConnection, this, [this] {
            client = server.nextPendingConnection();
            ++connections;
            connect(client, &QWebSocket::textMessageReceived, this, [this](const QString &message) {
                received.append(QJsonDocument::fromJson(message.toUtf8()).object());
            });
        });
    }

    bool listen(quint16 port = 0) { return server.listen(QHostAddress::LocalHost, port); }
    quint16 port() const { return server.serverPort(); }

    void send(const QJsonObject &message)
    {
        QVERIFY(client);
        client->sendTextMessage(QString::fromUtf8(QJsonDocument(message).toJson(QJsonDocument::Compact)));
    }

    void sendEvent(const QString &type, const QJsonObject &payload)
    {
        send(QJsonObject{{"type", type}, {"payload", payload}});
    }

    // The last auth message received, or an empty object.
    QJsonObject lastAuth() const
    {
        for (qsizetype i = received.size() - 1; i >= 0; --i)
            if (received.at(i).value("type").toString() == "auth")
                return received.at(i).value("payload").toObject();
        return QJsonObject();
    }

    int authCount() const
    {
        int count = 0;
        for (const QJsonObject &message : received)
            if (message.value("type").toString() == "auth")
                ++count;
        return count;
    }
};

QJsonObject channel(int id, const QString &name)
{
    return QJsonObject{{"id", id}, {"properties", QJsonObject{{"name", name}}}};
}

QJsonObject clientInfo(int id, int channelId, const QJsonObject &properties)
{
    return QJsonObject{{"id", id}, {"channelId", channelId}, {"properties", properties}};
}

// Two servers: 1 (I am client 5) and 2, in use (I am client 7).
QJsonObject authReply(const QString &apiKey)
{
    const QJsonObject first{
        {"id", 1}, {"clientId", 5},
        {"channelInfos", QJsonObject{{"rootChannels", QJsonArray{channel(1, "Lobby")}},
                                     {"subChannels", QJsonObject()}}},
        {"clientInfos", QJsonArray{clientInfo(5, 1, QJsonObject{{"nickname", "Me on 1"}})}}};
    const QJsonObject second{
        {"id", 2}, {"clientId", 7},
        {"channelInfos", QJsonObject{{"rootChannels", QJsonArray{channel(10, "Games")}},
                                     {"subChannels", QJsonObject{{"10", QJsonArray{channel(11, "Squad")}}}}}},
        {"clientInfos", QJsonArray{
             clientInfo(7, 11, QJsonObject{{"nickname", "Me"}, {"inputMuted", false}, {"outputMuted", true},
                                           {"inputHardware", true}, {"outputHardware", true}}),
             clientInfo(8, 11, QJsonObject{{"nickname", "Friend"}, {"flagTalking", true}})}}};
    return QJsonObject{
        {"type", "auth"},
        {"payload", QJsonObject{{"apiKey", apiKey}, {"connections", QJsonArray{first, second}},
                                {"currentConnectionId", 2}}},
        {"status", QJsonObject{{"code", 0}, {"message", "ok"}}}};
}

} // namespace

class TestRemoteApps : public QObject
{
    Q_OBJECT

private slots:
    void notRunning();
    void allowsAndFollows();
    void sendsTheStoredKey();
    void forgetsARefusedKey_data();
    void forgetsARefusedKey();
    void deniedStopsAsking();
};

void TestRemoteApps::notRunning()
{
    FakeTeamSpeak fake;
    QVERIFY(fake.listen());
    const quint16 port = fake.port();
    fake.server.close();

    TsRemoteApps remote(QStringLiteral("1.2.3"));
    remote.start(QString(), port, retryMs);
    QTest::qWait(4 * retryMs);
    QCOMPARE(remote.state(), TsRemoteApps::Off);
    QVERIFY(!remote.server());
}

void TestRemoteApps::allowsAndFollows()
{
    FakeTeamSpeak fake;
    QVERIFY(fake.listen());
    TsRemoteApps remote(QStringLiteral("1.2.3"));
    QSignalSpy keys(&remote, &TsRemoteApps::apiKeyChanged);
    remote.start(QString(), fake.port(), retryMs);

    // The first connection: an empty key, then TeamSpeak asks the user.
    QTRY_COMPARE(fake.authCount(), 1);
    const QJsonObject auth = fake.lastAuth();
    QCOMPARE(auth.value("identifier").toString(), QStringLiteral("io.github.loklakhs.lcdhost"));
    QVERIFY(QRegularExpression("^[a-z.]+$").match(auth.value("identifier").toString()).hasMatch());
    QCOMPARE(auth.value("name").toString(), QStringLiteral("LCDHost"));
    QCOMPARE(auth.value("version").toString(), QStringLiteral("1.2.3"));
    QVERIFY(!auth.value("description").toString().isEmpty());
    QCOMPARE(auth.value("content").toObject().value("apiKey").toString(), QString());
    QTRY_COMPARE(remote.state(), TsRemoteApps::Waiting);
    QVERIFY(!remote.server());

    // Allowed: the key to store, and the server tab in use.
    fake.send(authReply("key-1"));
    QTRY_COMPARE(remote.state(), TsRemoteApps::Ready);
    QCOMPARE(keys.count(), 1);
    QCOMPARE(keys.at(0).at(0).toString(), QStringLiteral("key-1"));
    const TsRemoteApps::Server *server = remote.server();
    QVERIFY(server);
    QCOMPARE(server->myClientId, 7);
    QCOMPARE(server->channels.value(10), QStringLiteral("Games"));
    QCOMPARE(server->channels.value(11), QStringLiteral("Squad"));
    QCOMPARE(server->clients.value(7).nickname, QStringLiteral("Me"));
    QCOMPARE(server->clients.value(7).channelId, 11);
    QVERIFY(!server->clients.value(7).inputMuted);
    QVERIFY(server->clients.value(7).outputMuted);
    QVERIFY(server->clients.value(8).talking);

    // Talking: 1 is heard, 2 (microphone deactivated) is not.
    fake.sendEvent("talkStatusChanged", QJsonObject{{"connectionId", 2}, {"clientId", 8}, {"status", 0}, {"isWhisper", false}});
    QTRY_VERIFY(!remote.server()->clients.value(8).talking);
    fake.sendEvent("talkStatusChanged", QJsonObject{{"connectionId", 2}, {"clientId", 7}, {"status", 1}, {"isWhisper", false}});
    QTRY_VERIFY(remote.server()->clients.value(7).talking);
    fake.sendEvent("talkStatusChanged", QJsonObject{{"connectionId", 2}, {"clientId", 7}, {"status", 2}, {"isWhisper", false}});
    QTRY_VERIFY(!remote.server()->clients.value(7).talking);

    // Properties: only those in the event change.
    fake.sendEvent("clientPropertiesUpdated", QJsonObject{{"connectionId", 2}, {"clientId", 7},
                                                      {"properties", QJsonObject{{"nickname", "Me too"}, {"inputMuted", true}}}});
    QTRY_COMPARE(remote.server()->clients.value(7).nickname, QStringLiteral("Me too"));
    QVERIFY(remote.server()->clients.value(7).inputMuted);
    QVERIFY(remote.server()->clients.value(7).outputMuted);
    fake.sendEvent("clientSelfPropertyUpdated", QJsonObject{{"connectionId", 2}, {"flag", "outputMuted"},
                                                        {"oldValue", true}, {"newValue", false}});
    QTRY_VERIFY(!remote.server()->clients.value(7).outputMuted);

    // Moves, arrivals and departures.
    fake.sendEvent("clientMoved", QJsonObject{{"connectionId", 2}, {"clientId", 8}, {"oldChannelId", 11},
                                          {"newChannelId", 10}, {"visibility", 1},
                                          {"properties", QJsonObject{{"nickname", "Friend"}}}});
    QTRY_COMPARE(remote.server()->clients.value(8).channelId, 10);
    fake.sendEvent("clientMoved", QJsonObject{{"connectionId", 2}, {"clientId", 9}, {"oldChannelId", 0},
                                          {"newChannelId", 10}, {"visibility", 0},
                                          {"properties", QJsonObject{{"nickname", "Newcomer"}}}});
    QTRY_COMPARE(remote.server()->clients.value(9).nickname, QStringLiteral("Newcomer"));
    fake.sendEvent("clientMoved", QJsonObject{{"connectionId", 2}, {"clientId", 9}, {"oldChannelId", 10},
                                          {"newChannelId", 0}, {"visibility", 2}});
    QTRY_VERIFY(!remote.server()->clients.contains(9));
    fake.sendEvent("channelCreated", QJsonObject{{"connectionId", 2}, {"channelId", 12}, {"parentId", "10"},
                                             {"properties", QJsonObject{{"name", "AFK"}}}});
    QTRY_COMPARE(remote.server()->channels.value(12), QStringLiteral("AFK"));

    // Another server tab: the capture device follows the tab in use.
    fake.sendEvent("clientSelfPropertyUpdated", QJsonObject{{"connectionId", 1}, {"flag", "inputHardware"},
                                                        {"oldValue", false}, {"newValue", true}});
    QTRY_COMPARE(remote.server()->myClientId, 5);
    fake.sendEvent("connectStatusChanged", QJsonObject{{"connectionId", 1}, {"status", 0}, {"error", 0}});
    QTRY_COMPARE(remote.server()->myClientId, 7);

    // A new server: connected, then its channels and clients.
    fake.sendEvent("connectStatusChanged", QJsonObject{{"connectionId", 3}, {"status", 4}, {"error", 0},
                                                   {"info", QJsonObject{{"clientId", 4}}}});
    QTRY_COMPARE(remote.server()->myClientId, 4);
    fake.sendEvent("channels", QJsonObject{{"connectionId", 3},
                                       {"info", QJsonObject{{"rootChannels", QJsonArray{channel(1, "Default")}},
                                                            {"subChannels", QJsonObject()}}}});
    fake.sendEvent("clientMoved", QJsonObject{{"connectionId", 3}, {"clientId", 4}, {"oldChannelId", 0},
                                          {"newChannelId", 1}, {"visibility", 0},
                                          {"properties", QJsonObject{{"nickname", "Me on 3"}}}});
    QTRY_COMPARE(remote.server()->clients.value(4).nickname, QStringLiteral("Me on 3"));
    QCOMPARE(remote.server()->channels.value(1), QStringLiteral("Default"));

    // TeamSpeak closes: back to Off, and the key is kept.
    fake.client->close();
    QTRY_COMPARE(remote.state(), TsRemoteApps::Off);
    QVERIFY(!remote.server());
    QCOMPARE(keys.count(), 1);
}

void TestRemoteApps::sendsTheStoredKey()
{
    FakeTeamSpeak fake;
    QVERIFY(fake.listen());
    TsRemoteApps remote(QStringLiteral("1.2.3"));
    QSignalSpy keys(&remote, &TsRemoteApps::apiKeyChanged);
    remote.start(QStringLiteral("key-1"), fake.port(), retryMs);
    QTRY_COMPARE(fake.authCount(), 1);
    QCOMPARE(fake.lastAuth().value("content").toObject().value("apiKey").toString(), QStringLiteral("key-1"));
    fake.send(authReply("key-1"));
    QTRY_COMPARE(remote.state(), TsRemoteApps::Ready);
    QCOMPARE(keys.count(), 0);
}

void TestRemoteApps::forgetsARefusedKey_data()
{
    QTest::addColumn<bool>("withStatus");
    QTest::newRow("closed") << false;
    QTest::newRow("error status") << true;
}

// A revoked key: forgotten, and the next connection asks the user again.
void TestRemoteApps::forgetsARefusedKey()
{
    QFETCH(bool, withStatus);
    FakeTeamSpeak fake;
    QVERIFY(fake.listen());
    TsRemoteApps remote(QStringLiteral("1.2.3"));
    QSignalSpy keys(&remote, &TsRemoteApps::apiKeyChanged);
    remote.start(QStringLiteral("old-key"), fake.port(), retryMs);
    QTRY_COMPARE(fake.authCount(), 1);
    if (withStatus)
        fake.send(QJsonObject{{"type", "auth"}, {"payload", QJsonObject()},
                              {"status", QJsonObject{{"code", 1}, {"message", "invalid api key"}}}});
    else
        fake.client->close();
    QTRY_COMPARE(keys.count(), 1);
    QCOMPARE(keys.at(0).at(0).toString(), QString());
    QTRY_COMPARE(fake.authCount(), 2);
    QCOMPARE(fake.lastAuth().value("content").toObject().value("apiKey").toString(), QString());
}

// The user did not allow LCDHost: no more requests while TeamSpeak runs.
void TestRemoteApps::deniedStopsAsking()
{
    FakeTeamSpeak fake;
    QVERIFY(fake.listen());
    const quint16 port = fake.port();
    TsRemoteApps remote(QStringLiteral("1.2.3"));
    remote.start(QString(), port, retryMs);
    QTRY_COMPARE(fake.authCount(), 1);
    fake.client->close();
    QTRY_COMPARE(remote.state(), TsRemoteApps::Denied);

    // It only checks that TeamSpeak still runs.
    const int connections = fake.connections;
    QTRY_VERIFY(fake.connections > connections + 1);
    QCOMPARE(fake.authCount(), 1);
    QCOMPARE(remote.state(), TsRemoteApps::Denied);

    // Asked again on request.
    remote.askAgain();
    QTRY_COMPARE(fake.authCount(), 2);
    fake.client->close();
    QTRY_COMPARE(remote.state(), TsRemoteApps::Denied);

    // And again once TeamSpeak restarts.
    fake.server.close();
    QTRY_COMPARE(remote.state(), TsRemoteApps::Off);
    QVERIFY(fake.listen(port));
    QTRY_COMPARE(fake.authCount(), 3);
}

QTEST_GUILESS_MAIN(TestRemoteApps)
#include "tst_remoteapps.moc"
