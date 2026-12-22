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

#include "LH_UsbDisplay.h"
#include "TuringScreen.h"

#include <QDebug>
#include <QSerialPortInfo>

LH_PLUGIN(LH_UsbDisplay)

char __lcdhostplugin_xml[] =
"<?xml version=\"1.0\"?>"
"<lcdhostplugin>"
  "<id>USB Display</id>"
  "<rev>" STRINGIZE(REVISION) "</rev>"
  "<api>" STRINGIZE(LH_API_MAJOR) "." STRINGIZE(LH_API_MINOR) "</api>"
  "<ver>" STRINGIZE(VERSION) "\nr" STRINGIZE(REVISION) "</ver>"
  "<author>The LCDHost Revival contributors</author>"
  "<homepageurl><a href=\"https://github.com/LokLakh-s/LCDHost-Revival\">LCDHost Revival</a></homepageurl>"
  "<logourl></logourl>"
  "<shortdesc>"
  "Small USB screens for PC cases"
  "</shortdesc>"
  "<longdesc>"
  "<p>Drives the small USB screens sold for PC cases that use the \"revision A\" protocol: "
  "the Turing Smart Screen 3.5\" and the UsbMonitor 3.5\", 5\" and 7\".</p>"
  "<p>Not yet tried on a real screen: please report how it works with yours.</p>"
  "</longdesc>"
"</lcdhostplugin>";

namespace {

// In the order of TuringScreen::Orientation.
const QStringList orientations{QStringLiteral("Portrait"), QStringLiteral("Portrait, upside down"),
                               QStringLiteral("Landscape"), QStringLiteral("Landscape, upside down")};

const int settingFlags = LH_FLAG_NOSOURCE | LH_FLAG_NOSINK;

} // namespace

UsbScreenDevice::UsbScreenDevice(LH_QtPlugin *driver, TuringScreen *screen)
    : LH_QtDevice(driver), screen_(screen)
{
    const QSize size = screen->size();
    setDevid(QStringLiteral("UsbDisplay-%1-%2x%3").arg(screen->portName()).arg(size.width()).arg(size.height()));
    setName(QStringLiteral("%1 (%2x%3)").arg(screen->model()).arg(size.width()).arg(size.height()));
    setSize(size);
    setDepth(32);
    setAutoselect(true);
    arrive();
}

const char *UsbScreenDevice::render_qimage(QImage *image)
{
    if (image)
        screen_->showFrame(*image);
    return nullptr;
}

const char *LH_UsbDisplay::userInit()
{
    if (const char *error = LH_QtPlugin::userInit())
        return error;

    screen_ = new TuringScreen(this);
    connect(screen_, &TuringScreen::ready, this, &LH_UsbDisplay::screenReady);
    connect(screen_, &TuringScreen::failed, this, &LH_UsbDisplay::screenFailed);

    setup_status_ = new LH_Qt_QString(this, "^Status", QString(),
                                      LH_FLAG_NOSAVE_DATA | LH_FLAG_NOSAVE_LINK | settingFlags, lh_type_string_html);
    setup_orientation_ = new LH_Qt_QStringList(this, "Orientation", orientations, settingFlags);
    setup_orientation_->setValue(int(TuringScreen::Landscape));
    setup_orientation_->setHelp("Layouts are drawn in this orientation: landscape is wider than high.");
    setup_brightness_ = new LH_Qt_int(this, "Brightness", 50, 0, 100, settingFlags);
    setup_brightness_->setHelp("In percent.");
    connect(setup_orientation_, SIGNAL(changed()), this, SLOT(orientationChanged()));
    connect(setup_brightness_, SIGNAL(changed()), this, SLOT(brightnessChanged()));

    scan_.setInterval(3000);
    connect(&scan_, &QTimer::timeout, this, &LH_UsbDisplay::scan);
    showStatus(QStringLiteral("Looking for a screen..."));
    return nullptr;
}

void LH_UsbDisplay::userTerm()
{
    scan_.stop();
    removeDevice();
    if (screen_)
        screen_->close();
}

// LCDHost first calls polling() once the stored settings are applied.
int LH_UsbDisplay::polling()
{
    if (!started_)
    {
        started_ = true;
        scan();
        scan_.start();
    }
    return 0;
}

void LH_UsbDisplay::scan()
{
    if (screen_->isReady())
    {
        // Unplugged: the port is gone.
        const auto ports = QSerialPortInfo::availablePorts();
        for (const QSerialPortInfo &port : ports)
            if (port.portName() == screen_->portName())
                return;
        screenFailed(QStringLiteral("the screen was unplugged"));
        return;
    }
    if (screen_->isOpen())
        return;     // asking the screen for its model
    const auto ports = QSerialPortInfo::availablePorts();
    for (const QSerialPortInfo &port : ports)
        if (TuringScreen::matches(port))
        {
            screen_->open(port.portName(), TuringScreen::Orientation(setup_orientation_->value()),
                          setup_brightness_->value());
            return;
        }
    problem_.clear();
    showStatus(QStringLiteral("No screen found. Supported: Turing Smart Screen 3.5\", UsbMonitor 3.5\", 5\" and 7\"."));
}

void LH_UsbDisplay::screenReady()
{
    problem_.clear();
    removeDevice();
    device_ = new UsbScreenDevice(this, screen_);
    showStatus(QStringLiteral("%1 on %2: select it in the Devices tab if LCDHost has not.")
               .arg(screen_->model().toHtmlEscaped(), screen_->portName().toHtmlEscaped()));
}

void LH_UsbDisplay::screenFailed(const QString &error)
{
    removeDevice();
    screen_->close();
    if (error == problem_)
        return;     // tried again on the next scan: say it once
    problem_ = error;
    qWarning() << "LH_UsbDisplay:" << error;
    QString text = QStringLiteral("A screen was found but cannot be used: %1.").arg(error.toHtmlEscaped());
#ifdef Q_OS_LINUX
    text += QStringLiteral("<br/>If access is denied, add yourself to the group of the port "
                           "(usually <tt>dialout</tt> or <tt>uucp</tt>) and log in again.");
#endif
    showStatus(text);
}

void LH_UsbDisplay::orientationChanged()
{
    if (!started_)
        return;
    screen_->setOrientation(TuringScreen::Orientation(setup_orientation_->value()));
    if (screen_->isReady())
        screenReady();  // the device takes the new size
}

void LH_UsbDisplay::brightnessChanged()
{
    screen_->setBrightness(setup_brightness_->value());
}

void LH_UsbDisplay::removeDevice()
{
    if (device_)
    {
        device_->leave();
        delete device_.data();
    }
}

void LH_UsbDisplay::showStatus(const QString &text)
{
    if (setup_status_->value() != text)
        setup_status_->setValue(text);
}
