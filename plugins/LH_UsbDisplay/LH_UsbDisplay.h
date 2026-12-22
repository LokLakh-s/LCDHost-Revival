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

#ifndef LH_USBDISPLAY_H
#define LH_USBDISPLAY_H

#include "LH_QtDevice.h"
#include "LH_QtPlugin.h"
#include "LH_Qt_int.h"
#include "LH_Qt_QString.h"
#include "LH_Qt_QStringList.h"

#include <QPointer>
#include <QTimer>

class TuringScreen;

// The screen, for LCDHost: hands each frame to TuringScreen.
class UsbScreenDevice : public LH_QtDevice
{
    Q_OBJECT
    TuringScreen *screen_;

public:
    UsbScreenDevice(LH_QtPlugin *driver, TuringScreen *screen);
    const char *render_qimage(QImage *image) override;
};

// The small USB screens sold for PC cases (see TuringScreen.h).
class LH_UsbDisplay : public LH_QtPlugin
{
    Q_OBJECT

    TuringScreen *screen_ = nullptr;
    QPointer<UsbScreenDevice> device_;
    QTimer scan_;
    bool started_ = false;  // the stored settings are applied
    QString problem_;       // why the last screen found cannot be used

    LH_Qt_QStringList *setup_orientation_ = nullptr;
    LH_Qt_int *setup_brightness_ = nullptr;
    LH_Qt_QString *setup_status_ = nullptr;

    void removeDevice();
    void showStatus(const QString &text);

public:
    const char *userInit() override;
    void userTerm() override;
    int polling() override;

public slots:
    void scan();
    void screenReady();
    void screenFailed(const QString &error);
    void orientationChanged();
    void brightnessChanged();
};

#endif // LH_USBDISPLAY_H
