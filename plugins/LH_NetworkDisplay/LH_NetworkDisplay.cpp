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

#include "LH_NetworkDisplay.h"
#include "NetworkDisplayServer.h"

#include <QDebug>
#include <QNetworkInterface>
#include <QSettings>

LH_PLUGIN(LH_NetworkDisplay)

char __lcdhostplugin_xml[] =
"<?xml version=\"1.0\"?>"
"<lcdhostplugin>"
  "<id>Network Display</id>"
  "<rev>" STRINGIZE(REVISION) "</rev>"
  "<api>" STRINGIZE(LH_API_MAJOR) "." STRINGIZE(LH_API_MINOR) "</api>"
  "<ver>" STRINGIZE(VERSION) "\nr" STRINGIZE(REVISION) "</ver>"
  "<author>The LCDHost Revival contributors</author>"
  "<homepageurl><a href=\"https://github.com/LokLakh-s/LCDHost-Revival\">LCDHost Revival</a></homepageurl>"
  "<logourl></logourl>"
  "<shortdesc>"
  "A display of any size, shown on the devices of your network"
  "</shortdesc>"
  "<longdesc>"
  "<p>Shows a layout on a web page of your local network: open it on a phone, a tablet, "
  "a Raspberry Pi or any device with a web browser, or read its images from an ESP32.</p>"
  "<p>Turn it on and choose its size in the settings of this plugin, then select it "
  "in the Devices tab. Only those who have its access code see it.</p>"
  "</longdesc>"
"</lcdhostplugin>";

namespace {

// Kept on this computer, never in a layout.
const char codeSetting[] = "LH_NetworkDisplay/Code";

// The flags of a setting of this plugin, which is never linked to data.
const int settingFlags = LH_FLAG_NOSOURCE | LH_FLAG_NOSINK;

} // namespace

NetworkDisplayDevice::NetworkDisplayDevice(LH_QtPlugin *driver, NetworkDisplayServer *server, const QSize &size)
    : LH_QtDevice(driver), server_(server)
{
    setDevid(QStringLiteral("NetworkDisplay-%1x%2").arg(size.width()).arg(size.height()));
    setName(QStringLiteral("Network display %1x%2").arg(size.width()).arg(size.height()));
    setSize(size);
    setDepth(32);
    setAutoselect(false);
    arrive();
}

const char *NetworkDisplayDevice::render_qimage(QImage *image)
{
    if (image)
        server_->setFrame(*image);
    return nullptr;
}

const char *LH_NetworkDisplay::userInit()
{
    if (const char *error = LH_QtPlugin::userInit())
        return error;

    server_ = new NetworkDisplayServer(this);

    setup_enabled_ = new LH_Qt_bool(this, "^Show the network display", false, settingFlags);
    setup_enabled_->setHelp("Off by default: once on, the devices of your network that have the access code "
                            "can see the layout shown on this display.");
    setup_width_ = new LH_Qt_int(this, "Width", 480, 16, 1920, settingFlags);
    setup_height_ = new LH_Qt_int(this, "Height", 320, 16, 1200, settingFlags);
    setup_width_->setHelp("The size of the display in pixels: the size of the screen that shows it, "
                          "or smaller (the page scales the image to the screen).");
    setup_port_ = new LH_Qt_int(this, "Port", 8320, 1024, 65535, settingFlags);
    setup_port_->setHelp("The TCP port of the web page. Your firewall may ask whether LCDHost can accept connections.");
    setup_status_ = new LH_Qt_QString(this, "^Status", QString(),
                                      LH_FLAG_NOSAVE_DATA | LH_FLAG_NOSAVE_LINK | settingFlags, lh_type_string_html);
    setup_new_code_ = new LH_Qt_QString(this, "^NewCode", "New access code",
                                        LH_FLAG_NOSAVE_DATA | LH_FLAG_NOSAVE_LINK | settingFlags, lh_type_string_button);
    setup_new_code_->setHelp("Gives the display a new access code: the devices that use the old one stop showing it.");

    connect(setup_enabled_, SIGNAL(changed()), this, SLOT(apply()));
    connect(setup_width_, SIGNAL(changed()), this, SLOT(apply()));
    connect(setup_height_, SIGNAL(changed()), this, SLOT(apply()));
    connect(setup_port_, SIGNAL(changed()), this, SLOT(apply()));
    connect(setup_new_code_, SIGNAL(changed()), this, SLOT(newCode()));
    showStatus();
    return nullptr;
}

void LH_NetworkDisplay::userTerm()
{
    removeDevice();
    if (server_)
        server_->close();
}

// LCDHost first calls polling() once the stored settings are applied.
int LH_NetworkDisplay::polling()
{
    if (!started_)
    {
        started_ = true;
        apply();
    }
    return 0;
}

QString LH_NetworkDisplay::code()
{
    QSettings settings;
    QString code = settings.value(codeSetting).toString();
    if (code.isEmpty())
    {
        code = NetworkDisplayServer::newCode();
        settings.setValue(codeSetting, code);
    }
    return code;
}

void LH_NetworkDisplay::removeDevice()
{
    if (device_)
    {
        device_->leave();
        delete device_.data();
    }
}

void LH_NetworkDisplay::apply()
{
    if (!started_)
        return;
    if (!setup_enabled_->value())
    {
        removeDevice();
        server_->close();
        showStatus();
        return;
    }

    const quint16 port = quint16(setup_port_->value());
    if (!server_->isListening() || server_->port() != port)
    {
        server_->setCode(code());
        if (!server_->listen(port))
        {
            const QString problem = QStringLiteral("cannot use port %1 (%2): choose another port")
                    .arg(port).arg(server_->errorString().toHtmlEscaped());
            qWarning() << "LH_NetworkDisplay:" << problem;
            removeDevice();
            showStatus(problem);
            return;
        }
    }

    const QSize size(setup_width_->value(), setup_height_->value());
    if (!device_ || device_->size() != size)
    {
        removeDevice();
        device_ = new NetworkDisplayDevice(this, server_, size);
    }
    showStatus();
}

void LH_NetworkDisplay::newCode()
{
    QSettings().setValue(codeSetting, NetworkDisplayServer::newCode());
    if (server_->isListening())
    {
        // Ends the connections made with the old code.
        server_->close();
        apply();
    }
}

void LH_NetworkDisplay::showStatus(const QString &problem)
{
    const bool on = setup_enabled_->value() && server_->isListening();
    setup_new_code_->setVisible(on);
    if (!problem.isEmpty())
    {
        setup_status_->setValue(QStringLiteral("The network display is off: %1.").arg(problem));
        return;
    }
    if (!on)
    {
        setup_status_->setValue(QStringLiteral("The network display is off."));
        return;
    }

    // The addresses of this computer on the local network.
    QStringList addresses;
    const auto all = QNetworkInterface::allAddresses();
    for (const QHostAddress &address : all)
        if (address.protocol() == QAbstractSocket::IPv4Protocol && !address.isLoopback() &&
            !address.isLinkLocal())
            addresses << address.toString();
    addresses << QStringLiteral("localhost");

    const QString code = this->code();
    QString links;
    for (const QString &address : std::as_const(addresses))
        links += QStringLiteral("<br/>http://%1:%2/?code=%3").arg(address).arg(server_->port()).arg(code);
    setup_status_->setValue(QStringLiteral(
            "Open one of these addresses on a device of your network, then select "
            "<b>Network display %1x%2</b> in the Devices tab:%3"
            "<br/><br/>Images for other programs: /frame.png, /frame.jpg and /stream.mjpg (MJPEG), "
            "with the same <tt>?code=</tt>.")
            .arg(setup_width_->value()).arg(setup_height_->value()).arg(links));
}
