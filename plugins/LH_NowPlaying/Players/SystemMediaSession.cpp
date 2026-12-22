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

#include "SystemMediaSession.h"

#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>

#include <winrt/Windows.Foundation.h>
#include <winrt/Windows.Media.Control.h>
#include <winrt/Windows.Storage.Streams.h>

#include <chrono>
#include <condition_variable>
#include <deque>
#include <mutex>
#include <thread>

using namespace winrt::Windows::Media::Control;
using namespace winrt::Windows::Storage::Streams;

namespace
{
    std::mutex mutex;
    std::condition_variable wake;
    std::thread worker;
    bool stopping = false;
    std::deque<SystemMedia::Command> commands;
    SystemMediaSnapshot latest;

    // "Spotify.exe" -> "Spotify", "Microsoft.ZuneMusic_8wekyb3d8bbwe!Microsoft.ZuneMusic" -> "ZuneMusic".
    std::wstring playerName(std::wstring id)
    {
        const std::wstring exe = L".exe";
        if (id.size() > exe.size() && _wcsicmp(id.c_str() + id.size() - exe.size(), exe.c_str()) == 0)
            id.resize(id.size() - exe.size());
        const auto bang = id.find(L'!');
        if (bang != std::wstring::npos)
        {
            id.resize(bang);
            const auto underscore = id.find(L'_');
            if (underscore != std::wstring::npos)
                id.resize(underscore);
            const auto dot = id.rfind(L'.');
            if (dot != std::wstring::npos)
                id.erase(0, dot + 1);
        }
        return id;
    }

    std::vector<std::uint8_t> readCover(const GlobalSystemMediaTransportControlsSessionMediaProperties &properties)
    {
        std::vector<std::uint8_t> data;
        const IRandomAccessStreamReference thumbnail = properties.Thumbnail();
        if (!thumbnail)
            return data;
        const IRandomAccessStreamWithContentType stream = thumbnail.OpenReadAsync().get();
        const auto size = static_cast<std::uint32_t>(stream.Size());
        if (size == 0 || size > 16 * 1024 * 1024)
            return data;
        DataReader reader(stream);
        reader.LoadAsync(size).get();
        data.resize(size);
        reader.ReadBytes(data);
        return data;
    }

    void run(const GlobalSystemMediaTransportControlsSessionManager &manager, SystemMediaSnapshot &state, unsigned &coverTries)
    {
        std::deque<SystemMedia::Command> pending;
        {
            std::lock_guard<std::mutex> lock(mutex);
            pending.swap(commands);
        }

        const GlobalSystemMediaTransportControlsSession session = manager.GetCurrentSession();
        if (!session)
        {
            state.active = false;
            return;
        }

        for (SystemMedia::Command command : pending)
        {
            switch (command)
            {
            case SystemMedia::Play: session.TryPlayAsync().get(); break;
            case SystemMedia::Pause: session.TryPauseAsync().get(); break;
            case SystemMedia::Stop: session.TryStopAsync().get(); break;
            case SystemMedia::Next: session.TrySkipNextAsync().get(); break;
            case SystemMedia::Previous: session.TrySkipPreviousAsync().get(); break;
            }
        }

        state.active = true;
        state.app = playerName(std::wstring(session.SourceAppUserModelId()));

        const auto properties = session.TryGetMediaPropertiesAsync().get();
        const std::wstring title(properties.Title());
        const std::wstring artist(properties.Artist());
        const std::wstring album(properties.AlbumTitle());
        if (title != state.title || artist != state.artist || album != state.album)
        {
            state.title = title;
            state.artist = artist;
            state.album = album;
            ++state.track;
            state.cover.clear();
            ++state.coverVersion;
            coverTries = 0;
        }
        // Players often set the cover art a moment after the title.
        if (state.cover.empty() && coverTries < 10)
        {
            ++coverTries;
            state.cover = readCover(properties);
            if (!state.cover.empty())
                ++state.coverVersion;
        }

        switch (session.GetPlaybackInfo().PlaybackStatus())
        {
        case GlobalSystemMediaTransportControlsSessionPlaybackStatus::Playing: state.status = 1; break;
        case GlobalSystemMediaTransportControlsSessionPlaybackStatus::Paused: state.status = 2; break;
        default: state.status = 0; break;
        }

        // The timeline is only updated now and then: add the time elapsed
        // since, while playing.
        using std::chrono::duration_cast;
        using std::chrono::seconds;
        const auto timeline = session.GetTimelineProperties();
        const auto length = timeline.EndTime() - timeline.StartTime();
        auto position = timeline.Position() - timeline.StartTime();
        if (state.status == 1 && timeline.LastUpdatedTime().time_since_epoch().count() > 0)
            position += winrt::clock::now() - timeline.LastUpdatedTime();
        state.duration = length.count() > 0 ? unsigned(duration_cast<seconds>(length).count()) : 0;
        const long long played = duration_cast<seconds>(position).count();
        state.position = played < 0 ? 0 : unsigned(played);
        if (state.duration && state.position > state.duration)
            state.position = state.duration;
    }

    void work()
    {
        winrt::init_apartment(winrt::apartment_type::multi_threaded);
        try
        {
            const auto manager = GlobalSystemMediaTransportControlsSessionManager::RequestAsync().get();
            SystemMediaSnapshot state;
            unsigned coverTries = 0;
            for (;;)
            {
                try
                {
                    run(manager, state, coverTries);
                }
                catch (const winrt::hresult_error &)
                {
                    // The session went away while being read: try again.
                    state.active = false;
                }
                std::unique_lock<std::mutex> lock(mutex);
                latest = state;
                if (wake.wait_for(lock, std::chrono::milliseconds(500), [] { return stopping || !commands.empty(); }) && stopping)
                    break;
            }
        }
        catch (const winrt::hresult_error &e)
        {
            OutputDebugStringW((L"LH_NowPlaying: system media sessions unavailable: " + std::wstring(e.message())).c_str());
        }
        winrt::uninit_apartment();
    }
}

bool SystemMedia::snapshot(SystemMediaSnapshot &snapshot)
{
    std::lock_guard<std::mutex> lock(mutex);
    if (!worker.joinable())
    {
        stopping = false;
        worker = std::thread(work);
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
    {
        std::lock_guard<std::mutex> lock(mutex);
        if (!worker.joinable())
            return;
        stopping = true;
        wake.notify_all();
    }
    worker.join();
    std::lock_guard<std::mutex> lock(mutex);
    latest = SystemMediaSnapshot();
    commands.clear();
}
