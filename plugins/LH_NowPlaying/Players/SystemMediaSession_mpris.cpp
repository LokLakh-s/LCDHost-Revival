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

// The Linux version of SystemMediaSession.h: the players that the desktop's
// media controls show, through MPRIS (org.mpris.MediaPlayer2.* on the
// session D-Bus): Spotify, VLC, Rhythmbox, Elisa, browsers... A worker thread
// reads them every half second, as the Windows version does.

#include "SystemMediaSession.h"

#include <QDBusArgument>
#include <QDBusConnection>
#include <QDBusConnectionInterface>
#include <QDBusMessage>
#include <QDBusReply>
#include <QEventLoop>
#include <QFile>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QStringList>
#include <QThread>
#include <QUrl>
#include <QVariantMap>

#include <chrono>
#include <condition_variable>
#include <deque>
#include <memory>
#include <mutex>

namespace
{
    const QString kPrefix = QStringLiteral("org.mpris.MediaPlayer2.");
    const QString kPath = QStringLiteral("/org/mpris/MediaPlayer2");
    const QString kRoot = QStringLiteral("org.mpris.MediaPlayer2");
    const QString kPlayer = QStringLiteral("org.mpris.MediaPlayer2.Player");
    const QString kConnection = QStringLiteral("lh_nowplaying_mpris");
    // A player that hangs cannot hold the others up for longer.
    const int kTimeout = 1000;
    const qint64 kMaxCover = 16 * 1024 * 1024;

    std::mutex mutex;
    std::condition_variable wake;
    QThread *worker = nullptr;
    bool stopping = false;
    std::deque<SystemMedia::Command> commands;
    SystemMediaSnapshot latest;

    // Nested D-Bus values arrive as QDBusArgument.
    QVariantMap toMap(const QVariant &value)
    {
        if (value.userType() == qMetaTypeId<QDBusArgument>())
            return qdbus_cast<QVariantMap>(value.value<QDBusArgument>());
        return value.toMap();
    }

    // xesam:artist is a list of strings; some players send a string.
    QStringList toStrings(const QVariant &value)
    {
        if (value.userType() == qMetaTypeId<QDBusArgument>())
            return qdbus_cast<QStringList>(value.value<QDBusArgument>());
        if (value.userType() == QMetaType::QString)
            return QStringList(value.toString());
        return value.toStringList();
    }

    QVariantMap properties(QDBusConnection &bus, const QString &service, const QString &interface)
    {
        QDBusMessage call = QDBusMessage::createMethodCall(
            service, kPath, QStringLiteral("org.freedesktop.DBus.Properties"), QStringLiteral("GetAll"));
        call << interface;
        const QDBusMessage reply = bus.call(call, QDBus::Block, kTimeout);
        if (reply.type() != QDBusMessage::ReplyMessage || reply.arguments().isEmpty())
            return QVariantMap();
        return toMap(reply.arguments().constFirst());
    }

    int statusOf(const QVariantMap &player)
    {
        const QString status = player.value(QStringLiteral("PlaybackStatus")).toString();
        return status == QLatin1String("Playing") ? 1 : status == QLatin1String("Paused") ? 2 : 0;
    }

    // The cover art: a local file, or a web address (Spotify).
    std::vector<std::uint8_t> readCover(const QString &address)
    {
        const QUrl url(address);
        QByteArray data;
        if (url.isLocalFile())
        {
            QFile file(url.toLocalFile());
            if (file.size() <= kMaxCover && file.open(QIODevice::ReadOnly))
                data = file.readAll();
        }
        else if (url.scheme() == QLatin1String("https") || url.scheme() == QLatin1String("http"))
        {
            QNetworkAccessManager network;
            QNetworkRequest request(url);
            request.setTransferTimeout(5000);
            std::unique_ptr<QNetworkReply> reply(network.get(request));
            QEventLoop loop;
            QObject::connect(reply.get(), &QNetworkReply::finished, &loop, &QEventLoop::quit);
            loop.exec();
            if (reply->error() == QNetworkReply::NoError)
                data = reply->read(kMaxCover + 1);
        }
        if (data.isEmpty() || data.size() > kMaxCover)
            return std::vector<std::uint8_t>();
        return std::vector<std::uint8_t>(data.cbegin(), data.cend());
    }

    struct Reader
    {
        QString service;     // the player followed
        QString coverUrl;
        unsigned coverTries = 0;
    };

    void run(QDBusConnection &bus, SystemMediaSnapshot &state, Reader &reader)
    {
        std::deque<SystemMedia::Command> pending;
        {
            std::lock_guard<std::mutex> lock(mutex);
            pending.swap(commands);
        }

        // The player shown: one that plays, else the one followed so far,
        // else one that is paused.
        QStringList services;
        const QDBusReply<QStringList> names = bus.interface()->registeredServiceNames();
        if (names.isValid())
            for (const QString &name : names.value())
                if (name.startsWith(kPrefix))
                    services << name;
        services.sort();
        QString best;
        QVariantMap bestPlayer;
        int bestScore = -1;
        for (const QString &service : services)
        {
            const QVariantMap player = properties(bus, service, kPlayer);
            if (player.isEmpty())
                continue;
            const int status = statusOf(player);
            const int score = (status == 1 ? 4 : status == 2 ? 2 : 0) + (service == reader.service ? 1 : 0);
            if (score > bestScore)
            {
                best = service;
                bestPlayer = player;
                bestScore = score;
            }
        }
        if (best.isEmpty())
        {
            state.active = false;
            reader.service.clear();
            return;
        }

        for (SystemMedia::Command command : pending)
        {
            static const char *const methods[] = { "Play", "Pause", "Stop", "Next", "Previous" };
            bus.send(QDBusMessage::createMethodCall(best, kPath, kPlayer, QLatin1String(methods[command])));
        }

        if (best != reader.service)
        {
            reader.service = best;
            const QString identity = properties(bus, best, kRoot).value(QStringLiteral("Identity")).toString();
            state.app = (identity.isEmpty() ? best.mid(kPrefix.size()) : identity).toStdWString();
            state.title.clear();
            state.artist.clear();
            state.album.clear();
        }
        state.active = true;

        const QVariantMap metadata = toMap(bestPlayer.value(QStringLiteral("Metadata")));
        const std::wstring title = metadata.value(QStringLiteral("xesam:title")).toString().toStdWString();
        const std::wstring artist =
            toStrings(metadata.value(QStringLiteral("xesam:artist"))).join(QStringLiteral(", ")).toStdWString();
        const std::wstring album = metadata.value(QStringLiteral("xesam:album")).toString().toStdWString();
        const QString coverUrl = metadata.value(QStringLiteral("mpris:artUrl")).toString();
        if (title != state.title || artist != state.artist || album != state.album)
        {
            state.title = title;
            state.artist = artist;
            state.album = album;
            ++state.track;
        }
        // Players often set the cover art a moment after the title.
        if (coverUrl != reader.coverUrl)
        {
            reader.coverUrl = coverUrl;
            reader.coverTries = 0;
            if (!state.cover.empty())
            {
                state.cover.clear();
                ++state.coverVersion;
            }
        }
        if (state.cover.empty() && !reader.coverUrl.isEmpty() && reader.coverTries < 3)
        {
            ++reader.coverTries;
            state.cover = readCover(reader.coverUrl);
            if (!state.cover.empty())
                ++state.coverVersion;
        }

        state.status = statusOf(bestPlayer);
        // MPRIS times are in microseconds.
        const qlonglong length = metadata.value(QStringLiteral("mpris:length")).toLongLong();
        const qlonglong position = bestPlayer.value(QStringLiteral("Position")).toLongLong();
        state.duration = length > 0 ? unsigned(length / 1000000) : 0;
        state.position = position > 0 ? unsigned(position / 1000000) : 0;
        if (state.duration && state.position > state.duration)
            state.position = state.duration;
    }

    void work()
    {
        {
            QDBusConnection bus = QDBusConnection::connectToBus(QDBusConnection::SessionBus, kConnection);
            if (!bus.isConnected())
                qWarning("LH_NowPlaying: no session D-Bus, MPRIS players unavailable");
            SystemMediaSnapshot state;
            Reader reader;
            for (;;)
            {
                if (bus.isConnected())
                    run(bus, state, reader);
                std::unique_lock<std::mutex> lock(mutex);
                latest = state;
                if (wake.wait_for(lock, std::chrono::milliseconds(500), [] { return stopping || !commands.empty(); }) && stopping)
                    break;
            }
        }
        QDBusConnection::disconnectFromBus(kConnection);
    }
}

bool SystemMedia::snapshot(SystemMediaSnapshot &snapshot)
{
    std::lock_guard<std::mutex> lock(mutex);
    if (!worker)
    {
        stopping = false;
        worker = QThread::create(work);
        worker->start();
    }
    snapshot = latest;
    return snapshot.active;
}

void SystemMedia::command(Command command)
{
    std::lock_guard<std::mutex> lock(mutex);
    commands.push_back(command);
    wake.notify_all();
}

void SystemMedia::shutdown()
{
    QThread *thread = nullptr;
    {
        std::lock_guard<std::mutex> lock(mutex);
        if (!worker)
            return;
        stopping = true;
        wake.notify_all();
        thread = worker;
        worker = nullptr;
    }
    thread->wait();
    delete thread;
    std::lock_guard<std::mutex> lock(mutex);
    latest = SystemMediaSnapshot();
    commands.clear();
}
