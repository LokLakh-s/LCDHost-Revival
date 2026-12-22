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

#ifndef TURINGSCREEN_H
#define TURINGSCREEN_H

#include <QByteArray>
#include <QImage>
#include <QObject>
#include <QRect>
#include <QSerialPort>
#include <QSize>
#include <QString>
#include <QTimer>

class QSerialPortInfo;

// The small USB screens for PC cases that speak the "revision A" protocol:
// the Turing Smart Screen 3.5" and the UsbMonitor 3.5", 5" and 7". They are
// a USB serial port; commands are 6 bytes (four 10-bit coordinates and a
// command), and a bitmap command is followed by its pixels in RGB565.
// Learned from turing-smart-screen-python (GPL-3.0); not yet tried on a
// real screen.
class TuringScreen : public QObject
{
    Q_OBJECT

public:
    enum Orientation { Portrait = 0, ReversePortrait = 1, Landscape = 2, ReverseLandscape = 3 };

    enum Command : quint8 {
        Hello = 69,
        ScreenOff = 108,
        ScreenOn = 109,
        SetBrightness = 110,
        SetOrientation = 121,
        DisplayBitmap = 197
    };

    static const int helloTimeoutMs = 1000;

    static bool matches(const QSerialPortInfo &port);
    static QByteArray command(quint8 cmd, int x = 0, int y = 0, int ex = 0, int ey = 0);
    // The pixels of rect, row by row, in little-endian RGB565.
    static QByteArray rgb565(const QImage &image, const QRect &rect);
    // The smallest rectangle that holds every pixel that differs.
    static QRect changed(const QImage &before, const QImage &after);

    explicit TuringScreen(QObject *parent = nullptr);
    ~TuringScreen() override;

    // Opens the port and asks the screen for its model: ready() or failed()
    // follows.
    void open(const QString &portName, Orientation orientation, int brightness);
    // Turns the screen off and closes the port.
    void close();

    bool isReady() const { return ready_; }
    bool isOpen() const { return port_.isOpen(); }
    QString portName() const { return port_.portName(); }
    QString model() const { return model_; }
    // The size of the frames, in the orientation in use.
    QSize size() const;

    void setOrientation(Orientation orientation);
    void setBrightness(int percent);
    void showFrame(const QImage &frame);

signals:
    void ready();
    void failed(const QString &error);

private:
    void received();
    void helloDone();
    void written();
    void portError(QSerialPort::SerialPortError error);
    void sendOrientation();
    void send(const QImage &frame);

    QSerialPort port_;
    QTimer helloTimer_;
    QByteArray helloReply_;
    bool ready_ = false;
    bool reported_ = false;     // failed() was sent for this opening
    QString model_;
    QSize native_{320, 480};    // portrait
    Orientation orientation_ = Landscape;
    int brightness_ = 50;
    QImage shown_;              // what the screen shows
    QImage pending_;            // the next frame, while the port is busy
};

#endif // TURINGSCREEN_H
