/*
  Copyright (c) 2026 The LCDHost Revival contributors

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

#ifndef LH_HWINFOREADER_H
#define LH_HWINFOREADER_H

#include <QByteArray>
#include <QList>
#include <QString>

// The shared memory of HWiNFO 5 and later ("Shared Memory Support" in its
// settings): a header, then an array of sensors and an array of readings,
// each element of the size the header gives (elements grow at their end
// between versions). Kept free of Windows types so it can be tested anywhere.

#define HWiNFO_SM2_MAP_NAME     "Global\\HWiNFO_SENS_SM2"
#define HWiNFO_SM2_MUTEX_NAME   "Global\\HWiNFO_SM2_MUTEX"
#define HWiNFO_SM2_SIGNATURE    0x53695748u // "HWiS"; "DEAD" once HWiNFO stops sharing
#define HWiNFO_SM2_STRING_LEN   128
#define HWiNFO_SM2_UNIT_LEN     16

enum HWiNFO_SM2_ReadingType {
    HWiNFO_SM2_NONE = 0,
    HWiNFO_SM2_TEMPERATURE,
    HWiNFO_SM2_VOLTAGE,
    HWiNFO_SM2_FAN,
    HWiNFO_SM2_CURRENT,
    HWiNFO_SM2_POWER,
    HWiNFO_SM2_CLOCK,
    HWiNFO_SM2_USAGE,
    HWiNFO_SM2_OTHER
};

#pragma pack(push, 1)

struct HWiNFO_SM2_Header {
    quint32 signature;
    quint32 version;        // 2 and later: UTF-8 names follow the ANSI ones
    quint32 revision;
    qint64  pollTime;
    quint32 sensorOffset;
    quint32 sensorSize;
    quint32 sensorCount;
    quint32 readingOffset;
    quint32 readingSize;
    quint32 readingCount;
};

struct HWiNFO_SM2_Sensor {
    quint32 id;
    quint32 instance;
    char nameOriginal[HWiNFO_SM2_STRING_LEN];  // English [ANSI]
    char nameUser[HWiNFO_SM2_STRING_LEN];      // as shown, maybe renamed [ANSI]
    char nameUserUtf8[HWiNFO_SM2_STRING_LEN];  // version 2 and later
};

struct HWiNFO_SM2_Reading {
    quint32 type;           // HWiNFO_SM2_ReadingType
    quint32 sensorIndex;
    quint32 id;
    char labelOriginal[HWiNFO_SM2_STRING_LEN];
    char labelUser[HWiNFO_SM2_STRING_LEN];
    char unit[HWiNFO_SM2_UNIT_LEN];
    double value;
    double minimum;
    double maximum;
    double average;
    char labelUserUtf8[HWiNFO_SM2_STRING_LEN]; // version 2 and later
    char unitUtf8[HWiNFO_SM2_UNIT_LEN];        // version 2 and later
};

#pragma pack(pop)

struct HWiNFOReading
{
    int type = HWiNFO_SM2_NONE;     // HWiNFO_SM2_ReadingType
    QString sensor;
    QString label;
    QString unit;
    double value = 0;
};

enum class HWiNFOStatus {
    Ok,
    Stopped,    // HWiNFO no longer shares its sensors
    BadLayout   // too short, or elements outside the area
};

// A fixed-size string of HWiNFO, which may lack its terminating zero.
QByteArray hwinfoString(const char *data, int size);

// Reads a copy of the shared memory. ANSI names (before version 2) are
// decoded with the local 8-bit encoding.
HWiNFOStatus parseHWiNFOSM2(const QByteArray &data, QList<HWiNFOReading> *readings);

#endif // LH_HWINFOREADER_H
