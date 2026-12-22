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

#include "TuringScreen.h"

#include <QSerialPortInfo>

#include <cstring>

bool TuringScreen::matches(const QSerialPortInfo &port)
{
    if (port.serialNumber() == QLatin1String("USB35INCHIPSV2"))
        return true;    // Turing Smart Screen 3.5"
    return port.hasVendorIdentifier() && port.hasProductIdentifier() &&
           port.vendorIdentifier() == 0x1a86 && port.productIdentifier() == 0x5722;
}

QByteArray TuringScreen::command(quint8 cmd, int x, int y, int ex, int ey)
{
    QByteArray bytes(6, '\0');
    bytes[0] = char(x >> 2);
    bytes[1] = char(((x & 3) << 6) + (y >> 4));
    bytes[2] = char(((y & 15) << 4) + (ex >> 6));
    bytes[3] = char(((ex & 63) << 2) + (ey >> 8));
    bytes[4] = char(ey & 255);
    bytes[5] = char(cmd);
    return bytes;
}

QByteArray TuringScreen::rgb565(const QImage &image, const QRect &rect)
{
    const QImage rgb = image.convertToFormat(QImage::Format_RGB32);
    QByteArray bytes;
    bytes.reserve(rect.width() * rect.height() * 2);
    for (int y = rect.top(); y <= rect.bottom(); ++y)
    {
        const QRgb *line = reinterpret_cast<const QRgb *>(rgb.constScanLine(y));
        for (int x = rect.left(); x <= rect.right(); ++x)
        {
            const QRgb pixel = line[x];
            const quint16 value = quint16(((qRed(pixel) >> 3) << 11) | ((qGreen(pixel) >> 2) << 5) | (qBlue(pixel) >> 3));
            bytes.append(char(value & 0xff));
            bytes.append(char(value >> 8));
        }
    }
    return bytes;
}

QRect TuringScreen::changed(const QImage &before, const QImage &after)
{
    if (before.size() != after.size() || before.format() != after.format())
        return after.rect();
    const qsizetype lineBytes = after.width() * 4;
    int top = -1;
    int bottom = -1;
    for (int y = 0; y < after.height(); ++y)
        if (memcmp(before.constScanLine(y), after.constScanLine(y), size_t(lineBytes)) != 0)
        {
            if (top < 0)
                top = y;
            bottom = y;
        }
    if (top < 0)
        return QRect();
    int left = after.width();
    int right = -1;
    for (int y = top; y <= bottom; ++y)
    {
        const QRgb *a = reinterpret_cast<const QRgb *>(before.constScanLine(y));
        const QRgb *b = reinterpret_cast<const QRgb *>(after.constScanLine(y));
        for (int x = 0; x < after.width(); ++x)
            if (a[x] != b[x])
            {
                left = qMin(left, x);
                right = qMax(right, x);
            }
    }
    return QRect(QPoint(left, top), QPoint(right, bottom));
}

TuringScreen::TuringScreen(QObject *parent) : QObject(parent)
{
    helloTimer_.setSingleShot(true);
    connect(&helloTimer_, &QTimer::timeout, this, &TuringScreen::helloDone);
    connect(&port_, &QSerialPort::readyRead, this, &TuringScreen::received);
    connect(&port_, &QSerialPort::bytesWritten, this, &TuringScreen::written);
    connect(&port_, &QSerialPort::errorOccurred, this, &TuringScreen::portError);
}

TuringScreen::~TuringScreen()
{
    close();
}

void TuringScreen::open(const QString &portName, Orientation orientation, int brightness)
{
    close();
    orientation_ = orientation;
    brightness_ = brightness;
    port_.setPortName(portName);
    port_.setBaudRate(115200);
    port_.setFlowControl(QSerialPort::HardwareControl);
    reported_ = false;
    if (!port_.open(QIODevice::ReadWrite))
    {
        // portError() has usually reported it already.
        if (!reported_)
        {
            reported_ = true;
            emit failed(port_.errorString());
        }
        return;
    }
    // Only the clones answer: the Turing 3.5" says nothing.
    helloReply_.clear();
    port_.write(QByteArray(6, char(Hello)));
    helloTimer_.start(helloTimeoutMs);
}

void TuringScreen::close()
{
    helloTimer_.stop();
    if (port_.isOpen())
    {
        if (ready_)
        {
            port_.write(command(ScreenOff));
            port_.waitForBytesWritten(500);
        }
        port_.close();
    }
    ready_ = false;
    shown_ = QImage();
    pending_ = QImage();
}

QSize TuringScreen::size() const
{
    if (orientation_ == Portrait || orientation_ == ReversePortrait)
        return native_;
    return native_.transposed();
}

void TuringScreen::received()
{
    if (!helloTimer_.isActive())
    {
        port_.readAll();
        return;
    }
    helloReply_ += port_.readAll();
    if (helloReply_.size() >= 6)
        helloDone();
}

void TuringScreen::helloDone()
{
    helloTimer_.stop();
    const QByteArray reply = helloReply_.left(6);
    if (reply == QByteArray(6, '\x01'))
    {
        model_ = QStringLiteral("UsbMonitor 3.5\"");
        native_ = QSize(320, 480);
    }
    else if (reply == QByteArray(6, '\x02'))
    {
        model_ = QStringLiteral("UsbMonitor 5\"");
        native_ = QSize(480, 800);
    }
    else if (reply == QByteArray(6, '\x03'))
    {
        model_ = QStringLiteral("UsbMonitor 7\"");
        native_ = QSize(600, 1024);
    }
    else
    {
        model_ = QStringLiteral("Turing Smart Screen 3.5\"");
        native_ = QSize(320, 480);
    }
    port_.write(command(ScreenOn));
    ready_ = true;
    setBrightness(brightness_);
    sendOrientation();
    emit ready();
}

void TuringScreen::setBrightness(int percent)
{
    brightness_ = qBound(0, percent, 100);
    if (ready_)
        port_.write(command(SetBrightness, 255 - brightness_ * 255 / 100));
}

void TuringScreen::setOrientation(Orientation orientation)
{
    if (orientation_ == orientation)
        return;
    orientation_ = orientation;
    if (ready_)
        sendOrientation();
}

// Also the size of the frames, in this orientation; the next frame is sent
// in full.
void TuringScreen::sendOrientation()
{
    const QSize oriented = size();
    QByteArray bytes = command(SetOrientation);
    bytes.append(char(orientation_ + 100));
    bytes.append(char(oriented.width() >> 8));
    bytes.append(char(oriented.width() & 255));
    bytes.append(char(oriented.height() >> 8));
    bytes.append(char(oriented.height() & 255));
    bytes.append(QByteArray(5, '\0'));
    port_.write(bytes);
    shown_ = QImage();
    pending_ = QImage();
}

void TuringScreen::showFrame(const QImage &frame)
{
    // No alpha on a screen: transparent parts are black.
    QImage rgb = frame.convertToFormat(QImage::Format_RGB32);
    if (rgb.size() != size())
        rgb = rgb.copy(QRect(QPoint(0, 0), size()));
    // One bitmap at a time: a frame that comes while the port is busy waits,
    // and only the newest one is kept.
    if (!ready_ || port_.bytesToWrite() > 0)
    {
        pending_ = rgb;
        return;
    }
    send(rgb);
}

void TuringScreen::send(const QImage &frame)
{
    const QRect rect = changed(shown_, frame);
    if (rect.isEmpty())
        return;
    port_.write(command(DisplayBitmap, rect.left(), rect.top(), rect.right(), rect.bottom()) + rgb565(frame, rect));
    shown_ = frame;
}

void TuringScreen::written()
{
    if (port_.bytesToWrite() > 0 || pending_.isNull() || !ready_)
        return;
    const QImage frame = pending_;
    pending_ = QImage();
    send(frame);
}

void TuringScreen::portError(QSerialPort::SerialPortError error)
{
    if (error == QSerialPort::NoError || error == QSerialPort::TimeoutError)
        return;
    const QString message = port_.errorString();
    helloTimer_.stop();
    ready_ = false;
    if (port_.isOpen())
        port_.close();
    if (!reported_)
    {
        reported_ = true;
        emit failed(message);
    }
}
