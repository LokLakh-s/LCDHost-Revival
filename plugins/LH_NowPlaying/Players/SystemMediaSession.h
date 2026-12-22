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

#ifndef SYSTEMMEDIASESSION_H
#define SYSTEMMEDIASESSION_H

// The player that the system's media controls show. On Windows, the media
// session of its volume and lock screen overlays (System Media Transport
// Controls: Spotify, browsers, the Media Player and Apple Music apps,
// foobar2000, MusicBee...), read with C++/WinRT in SystemMediaSession.cpp,
// which uses no Qt, whose keywords clash with C++/WinRT. On Linux, the MPRIS
// players of the session D-Bus, in SystemMediaSession_mpris.cpp.

#include <cstdint>
#include <string>
#include <vector>

struct SystemMediaSnapshot
{
    bool active = false;        // a player has a session
    std::wstring app;           // the player, from its application ID
    std::wstring title;
    std::wstring artist;
    std::wstring album;
    int status = 0;             // 0 stopped, 1 playing, 2 paused
    unsigned duration = 0;      // seconds, 0 when unknown
    unsigned position = 0;      // seconds
    unsigned track = 0;         // changes with the track
    unsigned coverVersion = 0;  // changes with the cover art
    std::vector<std::uint8_t> cover; // image file data, may be empty
};

namespace SystemMedia
{
    enum Command { Play, Pause, Stop, Next, Previous };

    // The latest state, read every half second by a worker thread that
    // starts on the first call. Returns snapshot.active.
    bool snapshot(SystemMediaSnapshot &snapshot);
    void command(Command command);
    // Stops the worker thread (when the plugin unloads).
    void shutdown();
}

#endif // SYSTEMMEDIASESSION_H
