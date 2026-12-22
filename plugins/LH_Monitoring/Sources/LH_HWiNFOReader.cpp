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

#include "LH_HWiNFOReader.h"

#include <QStringList>
#include <cstddef>
#include <cstring>

QByteArray hwinfoString(const char *data, int size)
{
    return QByteArray(data, int(qstrnlen(data, size)));
}

HWiNFOStatus parseHWiNFOSM2(const QByteArray &data, QList<HWiNFOReading> *readings)
{
    readings->clear();
    HWiNFO_SM2_Header header;
    if(data.size() < int(sizeof(header)))
        return HWiNFOStatus::BadLayout;
    memcpy(&header, data.constData(), sizeof(header));
    if(header.signature != HWiNFO_SM2_SIGNATURE)
        return HWiNFOStatus::Stopped;

    // Every element must lie inside the area; those of older versions are
    // shorter, down to the ANSI names.
    const quint64 total = quint64(data.size());
    if(header.sensorSize < offsetof(HWiNFO_SM2_Sensor, nameUserUtf8) ||
       header.readingSize < offsetof(HWiNFO_SM2_Reading, labelUserUtf8) ||
       quint64(header.sensorOffset) + quint64(header.sensorSize) * header.sensorCount > total ||
       quint64(header.readingOffset) + quint64(header.readingSize) * header.readingCount > total)
        return HWiNFOStatus::BadLayout;

    const bool utf8Sensors = header.version >= 2 && header.sensorSize >= sizeof(HWiNFO_SM2_Sensor);
    const bool utf8Readings = header.version >= 2 && header.readingSize >= sizeof(HWiNFO_SM2_Reading);

    QStringList sensors;
    sensors.reserve(int(header.sensorCount));
    for(quint32 i = 0; i < header.sensorCount; ++i)
    {
        HWiNFO_SM2_Sensor sensor = {};
        memcpy(&sensor, data.constData() + header.sensorOffset + quint64(i) * header.sensorSize,
               qMin<quint64>(header.sensorSize, sizeof(sensor)));
        sensors.append(utf8Sensors ?
                           QString::fromUtf8(hwinfoString(sensor.nameUserUtf8, HWiNFO_SM2_STRING_LEN)) :
                           QString::fromLocal8Bit(hwinfoString(sensor.nameUser, HWiNFO_SM2_STRING_LEN)));
    }

    readings->reserve(int(header.readingCount));
    for(quint32 i = 0; i < header.readingCount; ++i)
    {
        HWiNFO_SM2_Reading element = {};
        memcpy(&element, data.constData() + header.readingOffset + quint64(i) * header.readingSize,
               qMin<quint64>(header.readingSize, sizeof(element)));
        if(element.type == HWiNFO_SM2_NONE || element.type > HWiNFO_SM2_OTHER ||
           element.sensorIndex >= quint32(sensors.size()))
            continue;
        HWiNFOReading reading;
        reading.type = int(element.type);
        reading.sensor = sensors.at(int(element.sensorIndex));
        if(utf8Readings)
        {
            reading.label = QString::fromUtf8(hwinfoString(element.labelUserUtf8, HWiNFO_SM2_STRING_LEN));
            reading.unit = QString::fromUtf8(hwinfoString(element.unitUtf8, HWiNFO_SM2_UNIT_LEN));
        }
        else
        {
            reading.label = QString::fromLocal8Bit(hwinfoString(element.labelUser, HWiNFO_SM2_STRING_LEN));
            reading.unit = QString::fromLocal8Bit(hwinfoString(element.unit, HWiNFO_SM2_UNIT_LEN));
        }
        reading.value = element.value;
        readings->append(reading);
    }
    return HWiNFOStatus::Ok;
}
