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

#ifndef LH_NETWORKDISPLAY_H
#define LH_NETWORKDISPLAY_H

#include "LH_QtDevice.h"
#include "LH_QtPlugin.h"
#include "LH_Qt_bool.h"
#include "LH_Qt_int.h"
#include "LH_Qt_QString.h"

#include <QPointer>

class NetworkDisplayServer;

// The display: hands each frame to the server.
class NetworkDisplayDevice : public LH_QtDevice
{
    Q_OBJECT
    NetworkDisplayServer *server_;

public:
    NetworkDisplayDevice(LH_QtPlugin *driver, NetworkDisplayServer *server, const QSize &size);
    const char *render_qimage(QImage *image) override;
};

// A display of any size, shown on a web page of the local network: on a
// phone, a tablet, a Raspberry Pi or an ESP32. Off until turned on, and only
// shown to those who have its access code.
class LH_NetworkDisplay : public LH_QtPlugin
{
    Q_OBJECT

    NetworkDisplayServer *server_ = nullptr;
    QPointer<NetworkDisplayDevice> device_;
    bool started_ = false;  // the stored settings are applied

    LH_Qt_bool *setup_enabled_ = nullptr;
    LH_Qt_int *setup_width_ = nullptr;
    LH_Qt_int *setup_height_ = nullptr;
    LH_Qt_int *setup_port_ = nullptr;
    LH_Qt_QString *setup_status_ = nullptr;
    LH_Qt_QString *setup_new_code_ = nullptr;

    QString code();
    void removeDevice();
    void showStatus(const QString &problem = QString());

public:
    const char *userInit() override;
    void userTerm() override;
    int polling() override;

public slots:
    void apply();
    void newCode();
};

#endif // LH_NETWORKDISPLAY_H
