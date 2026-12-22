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

#ifndef __PLAYERSYSTEM_H__
#define __PLAYERSYSTEM_H__

#include "Player.h"

// Any player that publishes a Windows media session (see
// SystemMediaSession.h): title, artist, album, cover art, position, and the
// play, pause, stop, next and previous commands.
class CPlayerSystem : public CPlayer
{
public:
    virtual ~CPlayerSystem();
    static CPlayer* Create();
    // True when a player has a media session.
    static bool Available();
    // Stops reading the sessions (when the plugin unloads).
    static void Shutdown();

    virtual void Play();
    virtual void Pause();
    virtual void Stop();
    virtual void Next();
    virtual void Previous();
    virtual void UpdateData();
    virtual QString GetPlayer();

protected:
    CPlayerSystem();

private:
    static CPlayer* c_Player;
    unsigned m_Track;
    unsigned m_CoverVersion;
    QString m_App;
};

#endif
