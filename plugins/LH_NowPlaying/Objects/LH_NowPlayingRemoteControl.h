/*
  Copyright (c) 2009-2016 Johan Lindh <johan@linkdata.se>

  This file is part of LCDHost.

  LCDHost is free software: you can redistribute it and/or modify
  it under the terms of the GNU General Public License as published by
  the Free Software Foundation, either version 3 of the License, or
  (at your option) any later version.

  LCDHost is distributed in the hope that it will be useful,
  but WITHOUT ANY WARRANTY; without even the implied warranty of
  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
  GNU General Public License for more details.

  You should have received a copy of the GNU General Public License
  along with LCDHost.  If not, see <http://www.gnu.org/licenses/>.
*/

#ifndef LH_NOWPLAYINGREMOTECONTROL_H
#define LH_NOWPLAYINGREMOTECONTROL_H

#include <QDateTime>

#include <LH_QtInstance.h>
#include <LH_Qt_InputState.h>
#include <LH_Qt_QFileInfo.h>
#include "../LH_QtPlugin_NowPlaying.h"

class LH_NowPlayingRemoteControl : public LH_QtInstance
{
    Q_OBJECT

    // The player application comes from the layout: it only starts once the
    // user allowed that program here, as for the actions of the Cursor plugin.
    QString blockedProgram_;

protected:
    LH_Qt_InputState *setup_input_play_pause_;
    LH_Qt_InputState *setup_input_stop_;
    LH_Qt_InputState *setup_input_next_;
    LH_Qt_InputState *setup_input_prev_;
    LH_Qt_InputState *setup_input_shuffle_;
    LH_Qt_InputState *setup_input_repeat_;
    LH_Qt_InputState *setup_input_close_;
    LH_Qt_InputState *setup_input_open_;
    LH_Qt_QFileInfo *setup_player_file_;
    LH_Qt_QString *setup_blocked_;
    LH_Qt_QString *setup_allow_;

public:
    LH_NowPlayingRemoteControl();
    const char *userInit(){ hide(); return NULL; }
    static lh_class *classInfo();

public slots:
    void controlPlayPauseClick();
    void controlStopClick();
    void controlNextClick();
    void controlPrevClick();
    void controlCloseClick();
    void controlOpenClick();
    void controlRepeatClick();
    void controlShuffleClick();
    void allowBlocked();

};

#endif // LH_NOWPLAYINGREMOTECONTROL_H
