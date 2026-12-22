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

#include "PlayerSystem.h"
#include "SystemMediaSession.h"

#include <cstdio>

CPlayer* CPlayerSystem::c_Player = NULL;

CPlayerSystem::CPlayerSystem() : CPlayer(),
    m_Track(0),
    m_CoverVersion(0)
{
}

CPlayerSystem::~CPlayerSystem()
{
    c_Player = NULL;
}

CPlayer* CPlayerSystem::Create()
{
    if (!c_Player)
        c_Player = new CPlayerSystem();
    return c_Player;
}

bool CPlayerSystem::Available()
{
    SystemMediaSnapshot snapshot;
    return SystemMedia::snapshot(snapshot);
}

void CPlayerSystem::Shutdown()
{
    SystemMedia::shutdown();
}

void CPlayerSystem::Play() { SystemMedia::command(SystemMedia::Play); }
void CPlayerSystem::Pause() { SystemMedia::command(SystemMedia::Pause); }
void CPlayerSystem::Stop() { SystemMedia::command(SystemMedia::Stop); }
void CPlayerSystem::Next() { SystemMedia::command(SystemMedia::Next); }
void CPlayerSystem::Previous() { SystemMedia::command(SystemMedia::Previous); }

// "System" is the name the plugin settings know this player by; the name
// shown adds the application, as in "System (Spotify)".
QString CPlayerSystem::GetPlayer()
{
    return m_App.isEmpty() ? m_PlayerName : QString("%1 (%2)").arg(m_PlayerName, m_App);
}

void CPlayerSystem::UpdateData()
{
    SystemMediaSnapshot snapshot;
    if (!SystemMedia::snapshot(snapshot))
    {
        if (m_Initialized)
        {
            m_Initialized = false;
            ClearData();
        }
        return;
    }
    m_Initialized = true;
    m_App = QString::fromStdWString(snapshot.app);

    m_State = snapshot.status == 1 ? PLAYER_PLAYING : snapshot.status == 2 ? PLAYER_PAUSED : PLAYER_STOPPED;
    m_Duration = snapshot.duration;
    m_Position = snapshot.position;

    if (snapshot.track != m_Track)
    {
        m_Track = snapshot.track;
        m_Title = snapshot.title;
        m_Artist = snapshot.artist;
        m_Album = snapshot.album;
        ++m_TrackCount;
        if (m_Measures & MEASURE_LYRICS)
            FindLyrics();
    }

    if (snapshot.coverVersion != m_CoverVersion)
    {
        m_CoverVersion = snapshot.coverVersion;
        m_CoverPath.clear();
        if (!snapshot.cover.empty())
        {
            FILE* f = _wfopen(m_TempCoverPath.c_str(), L"wb");
            if (f)
            {
                const bool written = fwrite(snapshot.cover.data(), 1, snapshot.cover.size(), f) == snapshot.cover.size();
                fclose(f);
                if (written)
                    m_CoverPath = m_TempCoverPath;
            }
        }
    }
}
