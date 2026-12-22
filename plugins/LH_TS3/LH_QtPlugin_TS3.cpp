/**
  \file     LH_QtPlugin_TS3.cpp
  @author   Andy Bridges <triscopic@codeleap.co.uk>
  \legalese
    This module is based on original work by Johan Lindh.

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

#include "LH_QtPlugin_TS3.h"
#include <QRegularExpression>
#include <QSettings>

// Where the API key that TeamSpeak 5 or 6 gave is kept, on this computer.
static const char remoteKeySetting[] = "LH_TS3/RemoteAppsKey";

LH_PLUGIN(LH_QtPlugin_TS3)

char __lcdhostplugin_xml[] =
"<?xml version=\"1.0\"?>"
"<lcdhostplugin>"
  "<id>TS3</id>"
  "<rev>" STRINGIZE(REVISION) "</rev>"
  "<api>" STRINGIZE(LH_API_MAJOR) "." STRINGIZE(LH_API_MINOR) "</api>"
  "<ver>" STRINGIZE(VERSION) "\nr" STRINGIZE(REVISION) "</ver>"
  "<author>Andy \"Triscopic\" Bridges</author>"
  "<homepageurl><a href=\"http://www.codeleap.co.uk\">CodeLeap</a></homepageurl>"
  "<logourl></logourl>"
  "<shortdesc>"
    "Enables interaction with TeamSpeak 3, 5 and 6."
  "</shortdesc>"
  "<longdesc>"
    "<p>This plugin allows LCDHost to receive information from a running copy of TeamSpeak, such as the identity of people currently speaking.</p>"
    "<p>It can also display your current microphone / speak mute status, the name of the channel you are connected to and more.</p>"
    "<p>TeamSpeak 3 needs its ClientQuery plugin (and from 3.1.3 its API key). TeamSpeak 5 and 6 ask you to allow LCDHost the first time.</p>"
  "</longdesc>"
"</lcdhostplugin>";

const char *LH_QtPlugin_TS3::userInit()
{
    if( const char *err = LH_QtPlugin::userInit() ) return err;

    server_action_ = sa_disconnected;
    tryConnectTimer_.start();

    socket_ = new QTcpSocket(this);
    myclid_ = -1;
    pendingRegisters_ = 0;
    refreshNeeded_ = false;
    triedOnce_ = false;

    remote_ = new TsRemoteApps(QStringLiteral(STRINGIZE(VERSION)), this);
    usingRemote_ = false;

    setup_connection_details_ = new LH_Qt_QString(this, "^ConnectionDetails", QString(), LH_FLAG_NOSINK | LH_FLAG_NOSOURCE, lh_type_string_html );
    setup_ask_again_ = new LH_Qt_QString(this, "^AskAgain", "Ask TeamSpeak again",
                                         LH_FLAG_HIDDEN | LH_FLAG_NOSAVE_DATA | LH_FLAG_NOSAVE_LINK | LH_FLAG_NOSINK | LH_FLAG_NOSOURCE,
                                         lh_type_string_button);
    connect(setup_ask_again_, SIGNAL(changed()), this, SLOT(askAgain()));

    // Plugin settings are stored on this computer, never in a layout.
    setup_apikey_ = new LH_Qt_QString(this, "API Key", QString(), LH_FLAG_NOSINK | LH_FLAG_NOSOURCE);
    setup_apikey_->setHelp("TeamSpeak 3 only: from 3.1.3, it only answers programs that give the API key of its ClientQuery plugin. "
                           "Find it in TeamSpeak: Tools &gt; Options &gt; Addons &gt; ClientQuery &gt; Settings. "
                           "TeamSpeak 5 and 6 need no key: they ask you to allow LCDHost the first time.");
    connect(setup_apikey_, SIGNAL(changed()), this, SLOT(apiKeyChanged()));
    setup_talking_details_ = new LH_Qt_QString(this, "~hr1", QString(), LH_FLAG_NOSINK | LH_FLAG_NOSOURCE, lh_type_string_html );
    new LH_Qt_QString( this, "~hr2", "<hr/>", LH_FLAG_NOSINK | LH_FLAG_NOSOURCE , lh_type_string_html);

#ifdef TS3_USER_DEFINED_UID
    setup_nickname_expression_ = new LH_Qt_QString(this, "Nickname Expression", "", LH_FLAG_NOSINK | LH_FLAG_NOSOURCE);
    //setup_nickname_expression_->setTitle("Nickname:");
    setup_nickname_expression_->setHelp("Entering your nickname will enable the plugin to acquire additional information about your status.<br/><br/>Note that this field is actually a Regular Expression, so you can have it match multiple possible names. The first match it finds will be the one it uses.");
    connect(setup_nickname_expression_, SIGNAL(changed()), this, SLOT(updateMyDetails()));
#endif

    setup_user_detail_ = new LH_Qt_QString(this, "~hr3", "", LH_FLAG_NOSINK | LH_FLAG_NOSOURCE , lh_type_string_html);

    setup_nickname_ = new LH_Qt_QString(this, "Nickname", "", LH_FLAG_HIDDEN | LH_FLAG_READONLY | LH_FLAG_NOSAVE_LINK | LH_FLAG_NOSAVE_DATA | LH_FLAG_NOSINK);
    setup_nickname_->setPublishPath("/3rdParty/TeamSpeak 3/Nickname");

    setup_talking_ = new LH_Qt_QString(this, "Speaking", "", LH_FLAG_HIDDEN | LH_FLAG_READONLY | LH_FLAG_NOSAVE_LINK | LH_FLAG_NOSAVE_DATA | LH_FLAG_NOSINK);
    setup_talking_->setPublishPath("/3rdParty/TeamSpeak 3/Speaking");

    setup_talking_me_ = new LH_Qt_bool(this, "Self Speaking", false, LH_FLAG_HIDDEN | LH_FLAG_READONLY | LH_FLAG_NOSAVE_DATA | LH_FLAG_NOSAVE_LINK | LH_FLAG_NOSINK);
    setup_talking_me_->setPublishPath("/3rdParty/TeamSpeak 3/Self Speaking");

    setup_channelname_ = new LH_Qt_QString(this, "Channel", "", LH_FLAG_HIDDEN | LH_FLAG_READONLY | LH_FLAG_NOSAVE_DATA | LH_FLAG_NOSAVE_LINK | LH_FLAG_NOSINK);
    setup_channelname_->setPublishPath("/3rdParty/TeamSpeak 3/Channel Name");

    setup_connection_status_ = new LH_Qt_QStringList(this, "Connection Status", QStringList() << "Not Running" << "Not Connected" << "Connected", LH_FLAG_HIDDEN | LH_FLAG_READONLY | LH_FLAG_NOSAVE_DATA  | LH_FLAG_NOSAVE_LINK | LH_FLAG_NOSINK );
    setup_connection_status_->setPublishPath("/3rdParty/TeamSpeak 3/Connection Status");

    setup_microphone_status_ = new LH_Qt_QStringList(this, "Microphone Status", QStringList() << "N/A" << "None" << "Muted" << "Active",  LH_FLAG_READONLY | LH_FLAG_NOSAVE_DATA | LH_FLAG_NOSINK );
    setup_microphone_status_->setPublishPath("/3rdParty/TeamSpeak 3/Microphone Status");

    setup_speakers_status_   = new LH_Qt_QStringList(this, "Speaker Status"   , QStringList() << "N/A" << "None" << "Muted" << "Active",  LH_FLAG_READONLY | LH_FLAG_NOSAVE_DATA | LH_FLAG_NOSINK );
    setup_speakers_status_->setPublishPath("/3rdParty/TeamSpeak 3/Speaker Status");

    connect(setup_nickname_, SIGNAL(changed()), this, SLOT(updateMyDetails()));
    connect(socket_, SIGNAL(connected()), this, SLOT(TS3Connected()));
    connect(socket_, SIGNAL(disconnected()), this, SLOT(TS3Disconnected()));
    connect(socket_, SIGNAL(readyRead()), this, SLOT(TS3DataReceived()));
    connect(socket_, SIGNAL(errorOccurred(QAbstractSocket::SocketError)), this, SLOT(TS3ConnectionError(QAbstractSocket::SocketError)));
    connect(remote_, &TsRemoteApps::stateChanged, this, &LH_QtPlugin_TS3::remoteChanged);
    connect(remote_, &TsRemoteApps::serverChanged, this, &LH_QtPlugin_TS3::remoteChanged);
    connect(remote_, &TsRemoteApps::apiKeyChanged, this, &LH_QtPlugin_TS3::remoteKeyChanged);

    updateStatus(false);
    updateTalking(true);
    // No connection yet: the stored API Key is applied after userInit().
    return 0;
}

int LH_QtPlugin_TS3::polling()
{
    // LCDHost first calls polling() once the stored settings (API Key) are
    // applied, and the plugin never asks for it: the first connection waits
    // for this call. notify() can come before, right after loading.
    if( !triedOnce_ && server_action_ == sa_disconnected )
    {
        // TeamSpeak 5 and 6 (Remote Apps), and TeamSpeak 3 (ClientQuery):
        // only the running client accepts a connection.
        remote_->start(QSettings().value(remoteKeySetting).toString());
        openConnection();
    }
    return 0;
}

int LH_QtPlugin_TS3::notify( int code, void *param )
{
    // Retries every 5 s, once the first connection was attempted; not while
    // TeamSpeak 5 or 6 runs (TsRemoteApps retries by itself).
    if( triedOnce_ && !usingRemote_ && (code & LH_NOTE_SECOND) && server_action_ == sa_disconnected &&
        tryConnectTimer_.elapsed() >= 5000 )
        openConnection();
    return LH_NOTE_SECOND | LH_QtPlugin::notify(code, param);
}

void LH_QtPlugin_TS3::openConnection()
{
    triedOnce_ = true;
    switch(socket_->state())
    {
    case QAbstractSocket::UnconnectedState:
#ifdef TS3_DEBUG_MESSAGES
        qDebug() << "LH_TS3: Attempting to connect.";
#endif
        server_action_ = sa_connecting;
        socket_->connectToHost("127.0.0.1", 25639);
        break;
    case QAbstractSocket::ConnectedState:
#ifdef TS3_DEBUG_MESSAGES
        qWarning() << "LH_TS3: Cannot connect - already connected.";
#endif
        server_action_ = sa_reconnect;
        socket_->disconnectFromHost();
        break;
    case QAbstractSocket::ClosingState:
#ifdef TS3_DEBUG_MESSAGES
        qWarning() << "LH_TS3: Cannot connect - still closing previous connection.";
#endif
        server_action_ = sa_reconnect;
        break;
    default:
#ifdef TS3_DEBUG_MESSAGES
        qWarning() << "LH_TS3: Cannot connect - previous connection attempt was in progress - aborting.";
#endif
        server_action_ = sa_reconnect;
        socket_->abort();
    }
}

// Escapes a parameter value of the ClientQuery protocol.
static QString ts3Escape(QString value)
{
    value.replace('\\', "\\\\");
    value.replace('/', "\\/");
    value.replace(' ', "\\s");
    value.replace('|', "\\p");
    value.replace('\n', "\\n");
    value.replace('\r', "\\r");
    value.replace('\t', "\\t");
    return value;
}

void LH_QtPlugin_TS3::TS3Connected() {
#ifdef TS3_DEBUG_MESSAGES
    qDebug() << "LH_TS3: Connected";
#endif
    if(usingRemote_)
    {
        socket_->abort();
        return;
    }
    buffer_.clear();
    body_.clear();
    refreshNeeded_ = false;
    authProblem_.clear();
    usedKey_ = setup_apikey_->value().trimmed();
    updateStatus(true);
    if(usedKey_.isEmpty())
    {
        // TeamSpeak before 3.1.3 needs no key; later versions answer 1796.
        registerEvents();
        return;
    }
    server_action_ = sa_auth_pending;
    sendMessage("auth apikey=" + ts3Escape(usedKey_));
}

void LH_QtPlugin_TS3::registerEvents()
{
    static const char *const events[] = {
        "notifytalkstatuschange", "notifyconnectstatuschange",
        "notifyclientleftview", "notifycliententerview", "notifyclientupdated", "notifyclientmoved",
        "notifychannelcreated", "notifychanneledited", "notifychanneldeleted", "notifychannelmoved"
    };
    server_action_ = sa_eventregister_pending;
    pendingRegisters_ = 0;
    for(const char *event : events)
    {
        // schandlerid=0: every server tab of the client.
        sendMessage(QString("clientnotifyregister schandlerid=0 event=%1").arg(event));
        ++pendingRegisters_;
    }
}

void LH_QtPlugin_TS3::apiKeyChanged()
{
    if(setup_apikey_->value().trimmed() == usedKey_)
        return;
    authProblem_.clear();
    if(socket_->state() == QAbstractSocket::ConnectedState)
        openConnection();   // reconnects with the new key
}

void LH_QtPlugin_TS3::TS3Disconnected()
{
#ifdef TS3_DEBUG_MESSAGES
    qDebug() << "LH_TS3: Disconnected";
#endif
    if(usingRemote_)
    {
        server_action_ = sa_disconnected;
        return;
    }
    clients_.clear();
    channels_.clear();
    speakers_.clear();
    updateTalking();
    updateStatus(false);
    const bool reconnect = (server_action_ == sa_reconnect);
    server_action_ = sa_disconnected;
    if(reconnect)
        openConnection();
    else
        tryConnectTimer_.restart();
}

void LH_QtPlugin_TS3::TS3ConnectionError(QAbstractSocket::SocketError socketError)
{
    if(usingRemote_)
    {
        server_action_ = sa_disconnected;
        return;
    }
    if(socketError == QAbstractSocket::ConnectionRefusedError)
    {
        server_action_ = sa_disconnected;
        tryConnectTimer_.restart();
#ifdef TS3_DEBUG_MESSAGES
        qDebug() << "LH_TS3: Connection Refused - will try again in a few moments";
#endif
    }
    else
    {
        qWarning() << "LH_TS3: Connection Error - " << socket_->errorString();
        server_action_ = sa_disconnected;
        clients_.clear();
        channels_.clear();
        updateStatus(false);
        tryConnectTimer_.restart();
    }
}

responseResult LH_QtPlugin_TS3::parseResult(QString msg)
{
    static const QRegularExpression rx("^error id=(\\S+) msg=(\\S+)(?: extra_msg=(\\S+))?");
    QRegularExpressionMatch rxMatch;
    if(!(rxMatch = rx.match(msg)).hasMatch())
        return responseResult();
    else
        return responseResult(true, (rxMatch.captured(1)=="0"), (rxMatch.captured(1).toInt()), rxMatch.captured(2).replace("\\s"," "), rxMatch.captured(3).replace("\\s"," "));
}

// The client sends lines ending with "\n\r". A reply is any number of lines
// followed by an "error id=..." line; notifications are single lines that can
// come at any time, even between the lines of a reply.
void LH_QtPlugin_TS3::TS3DataReceived()
{
    if(usingRemote_)
    {
        socket_->readAll();
        return;
    }
    buffer_ += socket_->readAll();
    int end;
    while((end = buffer_.indexOf('\n')) >= 0)
    {
        const QString line = QString::fromUtf8(buffer_.left(end)).trimmed();
        buffer_.remove(0, end + 1);
        if(line.isEmpty())
            continue;
        if(line.startsWith("notify"))
        {
            handleNotification(line);
            continue;
        }
        const responseResult result = parseResult(line);
        if(!result.isResult)
        {
            body_ += line + '\n';
            continue;
        }
        const QString body = body_;
        body_.clear();
        handleReply(body, result);
    }
}

void LH_QtPlugin_TS3::handleNotification(const QString &line)
{
    static const QRegularExpression rxNotify("^notify(\\w*) schandlerid=([0-9]*) (.*)$");
    const QRegularExpressionMatch match = rxNotify.match(line);
    if(!match.hasMatch())
        return;
    const QString event = match.captured(1);
    if(event == "talkstatuschange")
        talkChanged(match.captured(3));
    else if(event == "connectstatuschange")
    {
        // Joining a server gives no other notification for ourselves.
        if(match.captured(3).contains("status=connection_established"))
            refresh();
        else if(match.captured(3).contains("status=disconnected"))
        {
            channels_.clear();
            clients_.clear();
            speakers_.clear();
            updateTalking();
            updateStatus(true);
        }
    }
    else if(QString("clientleftview,cliententerview,clientupdated,clientmoved,"
                    "channelcreated,channeledited,channeldeleted,channelmoved").split(',').contains(event))
        refresh();
}

// Reloads who we are, the channels and the clients, or does it once the
// request in progress is done: replies come in order, one request at a time.
void LH_QtPlugin_TS3::refresh()
{
    if(server_action_ != sa_listening)
    {
        if(server_action_ == sa_whoami_pending || server_action_ == sa_channellist_pending ||
           server_action_ == sa_clientlist_pending)
            refreshNeeded_ = true;
        return;
    }
#ifndef TS3_USER_DEFINED_UID
    request_WhoAmI();
#else
    request_ChannelList();
#endif
}

void LH_QtPlugin_TS3::handleReply(const QString &body, const responseResult &result)
{
    if(server_action_ == sa_auth_pending || (!result.isValid && result.errorCode == 1796))
    {
        if(result.isValid)
        {
            registerEvents();
            return;
        }
        // 1796 "currently not possible": TeamSpeak 3.1.3 or later without a
        // valid key. Any error to "auth" means the key was refused.
        // Every command sent before the refusal gets the same answer.
        server_action_ = sa_none;
        pendingRegisters_ = 0;
        if(!authProblem_.isEmpty())
            return;
        if(usedKey_.isEmpty())
            authProblem_ = "it needs its ClientQuery API key: enter it in <b>API Key</b> below";
        else
            authProblem_ = QString("it refused the API key (%1): check <b>API Key</b> below")
                    .arg(result.errorMessage.toHtmlEscaped());
        qWarning() << "LH_TS3: TeamSpeak refused the connection:" << result.errorCode << result.errorMessage;
        updateStatus(true);
        return;
    }

    if(!result.isValid)
    {
        if(result.errorCode == 1794)
        {
            // The client is running but not connected to a server.
            channels_.clear();
            clients_.clear();
            speakers_.clear();
            updateTalking();
#ifdef TS3_DEBUG_MESSAGES
            qDebug() << "LH_TS3: Client is not connected to a server.";
#endif
            updateStatus(true);
        }
        else
        {
            qWarning() << QString("LH_TS3: Unhandled Response Error: %1%2 (%3)").arg(result.errorMessage, (result.extraMessage==""?"":QString(" (%1)").arg(result.extraMessage))).arg(result.errorCode);
        }
        if(server_action_ == sa_whoami_pending || server_action_ == sa_channellist_pending ||
           server_action_ == sa_clientlist_pending)
        {
            // Wait for the next notification (such as joining a server).
            server_action_ = sa_listening;
            refreshNeeded_ = false;
            return;
        }
    }

    switch(server_action_)
    {
    case sa_eventregister_pending:
        if(--pendingRegisters_ > 0)
            break;
        server_action_ = sa_listening;
        refresh();
        break;
    case sa_whoami_pending:
    {
        static const QRegularExpression rxMyID("clid=([0-9]*) cid=([0-9]*)");
        const QRegularExpressionMatch match = rxMyID.match(body);
        if(match.hasMatch())
        {
            myclid_ = match.captured(1).toInt();
            updateMyDetails();
        }
        request_ChannelList();
        break;
    }
    case sa_channellist_pending:
        if(channels_.load(body))
        {
#ifdef TS3_USER_DEFINED_UID
            updateMyDetails();
#endif
            updateStatus(true,true,true);
#ifdef TS3_DEBUG_MESSAGES
            qDebug()<<"LH_TS3: Server has " << channels_.count() << " channel(s)";
#endif
        }
        request_ClientList();
        break;
    case sa_clientlist_pending:
        if(clients_.load(body))
            updateStatus(true,true,true,true);
        server_action_ = sa_listening;
        updateMyDetails();
        if(refreshNeeded_)
        {
            refreshNeeded_ = false;
            refresh();
        }
        break;
    case sa_none:
    case sa_disconnected:
    case sa_connecting:
    case sa_auth_pending:
    case sa_reconnect:
    case sa_listening:
        break;
    }
}

void LH_QtPlugin_TS3::request_WhoAmI()
{
    server_action_ = sa_whoami_pending;
    sendMessage("whoami");
}

void LH_QtPlugin_TS3::request_ChannelList()
{
    server_action_ = sa_channellist_pending;
    sendMessage("channellist");
}

void LH_QtPlugin_TS3::request_ClientList()
{
    server_action_ = sa_clientlist_pending;
    sendMessage("clientlist -voice");
}


int LH_QtPlugin_TS3::sendMessage(QString msg)
{
#ifdef TS3_DEBUG_MESSAGES
    qDebug() << QString(msg).toUtf8();
#endif
    return socket_->write(QString("%1\n").arg(msg).toUtf8());
}

void LH_QtPlugin_TS3::talkChanged(QString params)
{
    QRegularExpression rx("status=([0-9]*) isreceivedwhisper=([0-9]*) clid=([0-9]*)");
    QRegularExpressionMatch rxMatch;

    bool status = false;
    // bool whisper = false;
    int clid = -1;

    if((rxMatch = rx.match(params)).hasMatch())
    {
        status = (rxMatch.captured(1).toInt()==1);
        // whisper = (rxMatch.captured(2).toInt()==1);
        clid = rxMatch.captured(3).toInt();
    }

    if(status)
    {
        if(speakers_.contains(clid))
            return;
        speakers_.insert(clid, clients_.value(clid));
    } else {
        if(!speakers_.contains(clid))
            return;
        speakers_.remove(clid);
    }
    updateTalking();
}

void LH_QtPlugin_TS3::updateTalking(bool force)
{
    QString talkingNames = speakers_.toString();
    if(force || setup_talking_->value()!=talkingNames)
    {
#ifdef TS3_DEBUG_MESSAGES
        qDebug() << "Talking: " << talkingNames;
#endif
        setup_talking_->setValue(talkingNames);
        setup_talking_details_->setValue(QString("<hr/><table style='margin-left:4px'>"
                                        "<tr><td><img src=':/images/%2.png'/></td><td width='56' style='padding-left:5px;'>Talking:<img src=':/images/sizer.png'/></td>   <td><img src=':/images/sizer.png'/>%1</td> </tr>"
                                        "</table>")
                                        .arg(talkingNames)
                                        .arg(talkingNames==""? "empty" : "talking")
                                        );
        setup_talking_me_->setValue(speakers_.contains(myclid_));
        emit talkingChanged(talkingNames);
    }
}

void LH_QtPlugin_TS3::updateStatus(bool isRunning, bool isConnected, bool showChannels, bool showClients)
{
    setup_connection_details_->setValue(QString("<table style='margin-left:4px'>"
                                   "<tr><td><img src=':/images/%5.png'/></td><td style='padding-left:5px'>TeamSpeak is %1%2.</td></tr>"
                                   "</table>"
                                   "<hr/>"
                                   "<table style='margin-left:23px'>"
                                   "<tr><td><img src=':/images/sizer.png'/></td> <td width='56'>Channels:</td>  <td>%3</td></tr>"
                                   "<tr><td><img src=':/images/sizer.png'/></td> <td width='56'>Users:</td>     <td>%4</td></tr>"
                                   "</table>"
                                   )
            .arg(isRunning? "running" : "not running")
            .arg(!isRunning? "" : !authProblem_.isEmpty()? QString(", but ") + authProblem_ :
                 (isConnected? " and is connected" : " but is not connected"))
            .arg(showChannels? QString::number(channels_.count()) : "N/A")
            .arg(showClients? QString::number(clients_.count()) : "N/A")
            .arg(!isRunning? "notrunning" : (isConnected? "active" : "unconnected"))
            );
    setup_connection_status_->setValue(!isRunning? 0 : (!isConnected? 1 : 2));
    updateMyDetails();
}

void LH_QtPlugin_TS3::updateMyDetails()
{
#ifdef TS3_USER_DEFINED_UID
    myclid_ = clients_.findclid(setup_nickname_expression_->value());
#endif
    if(clients_.contains(myclid_))
    {
        clientdetail myClient = clients_.value(myclid_);
        channeldetail myChannel = channels_.value(myClient.cid);

        setup_user_detail_->setValue(QString("<hr/><table style='margin-left:23px'>"
                                            "<tr><td><img src=':/images/sizer.png'/></td> <td width='56'>Nickname:</td>   <td>%1</td></tr>"
                                            "<tr><td><img src=':/images/sizer.png'/></td> <td width='56'>Channel:</td>    <td>%2</td></tr>"
                                            "<tr><td><img src=':/images/sizer.png'/></td> <td width='56'>Microphone:</td> <td><img src=':/images/microphone%3.png'/></td></tr>"
                                            "<tr><td><img src=':/images/sizer.png'/></td> <td width='56'>Speakers:</td>   <td><img src=':/images/sound%4.png'/></td></tr>"
                                            "</table>")
                                    .arg(myClient.name)
                                    .arg(myChannel.name)
                                    .arg(!myClient.inputHardware? "-disabled" : (myClient.inputMuted? "-mute" : ""))
                                    .arg(!myClient.outputHardware? "-disabled" : (myClient.outputMuted? "-mute" : ""))
                                    );

        setup_microphone_status_->setValue(!myClient.inputHardware? 1 : (myClient.inputMuted? 2 : 3));
        setup_speakers_status_->setValue(!myClient.outputHardware? 1 : (myClient.outputMuted? 2 : 3));
        setup_channelname_->setValue(myChannel.name);
        setup_nickname_->setValue(myClient.name);
    } else {
        setup_user_detail_->setValue("");
        setup_microphone_status_->setValue(0);
        setup_speakers_status_->setValue(0);
        setup_channelname_->setValue("");
        setup_nickname_->setValue("");
    }
    emit myDetailsChanged();
}

// TeamSpeak 5 or 6 changed: copies the server tab in use into the lists that
// ClientQuery fills for TeamSpeak 3.
void LH_QtPlugin_TS3::remoteChanged()
{
    const TsRemoteApps::State state = remote_->state();
    setup_ask_again_->setVisible(state == TsRemoteApps::Denied);
    if(state == TsRemoteApps::Off && !usingRemote_)
        return;

    channels_.clear();
    clients_.clear();
    speakers_.clear();
    myclid_ = -1;

    if(state == TsRemoteApps::Off)
    {
        // TeamSpeak 5 or 6 stopped: back to ClientQuery, for TeamSpeak 3.
        usingRemote_ = false;
        authProblem_.clear();
        updateTalking();
        updateStatus(false);
        tryConnectTimer_.restart();
        return;
    }

    if(!usingRemote_)
    {
        usingRemote_ = true;
        if(socket_->state() != QAbstractSocket::UnconnectedState)
            socket_->abort();
        server_action_ = sa_disconnected;
    }

    const TsRemoteApps::Server *server = remote_->server();
    if(server)
    {
        myclid_ = server->myClientId;
        for(auto it = server->channels.cbegin(); it != server->channels.cend(); ++it)
        {
            channeldetail channel{};
            channel.cid = it.key();
            channel.name = it.value();
            channels_.insert(channel.cid, channel);
        }
        for(auto it = server->clients.cbegin(); it != server->clients.cend(); ++it)
        {
            clientdetail client{};
            client.clid = it.key();
            client.cid = it->channelId;
            client.name = it->nickname;
            client.talking = it->talking;
            client.inputMuted = it->inputMuted;
            client.outputMuted = it->outputMuted;
            client.inputHardware = it->inputHardware ? 1 : 0;
            client.outputHardware = it->outputHardware ? 1 : 0;
            clients_.insert(client.clid, client);
            if(client.talking)
                speakers_.insert(client.clid, client);
        }
    }

    if(state == TsRemoteApps::Waiting)
        authProblem_ = "it is waiting for you to allow LCDHost: accept its request in TeamSpeak";
    else if(state == TsRemoteApps::Denied)
        authProblem_ = "it did not allow LCDHost: click <b>Ask TeamSpeak again</b> to ask again";
    else
        authProblem_.clear();
    updateTalking();
    updateStatus(true, server != nullptr, server != nullptr, server != nullptr);
}

void LH_QtPlugin_TS3::remoteKeyChanged(const QString &apiKey)
{
    QSettings settings;
    if(apiKey.isEmpty())
        settings.remove(remoteKeySetting);
    else
        settings.setValue(remoteKeySetting, apiKey);
}

void LH_QtPlugin_TS3::askAgain()
{
    remote_->askAgain();
}
