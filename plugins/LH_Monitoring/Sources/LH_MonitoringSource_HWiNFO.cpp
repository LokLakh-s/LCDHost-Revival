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

#include "LH_MonitoringSource_HWiNFO.h"

#include "LH_HWiNFOReader.h"

#include <QSet>
#include <utility>

LH_MonitoringSource_HWiNFO::LH_MonitoringSource_HWiNFO(LH_QtObject *parent): LH_MonitoringSource(parent, "HWiNFO", true) {}

bool LH_MonitoringSource_HWiNFO::doUpdate()
{
#ifndef Q_OS_WIN
    return false;
#else
    if(updateFromSM2())
        return true;
    return updateFromLegacy();
#endif
}

// HWiNFO 5 and later ("Shared Memory Support" in its settings).
bool LH_MonitoringSource_HWiNFO::updateFromSM2()
{
#ifndef Q_OS_WIN
    return false;
#else
    HANDLE filemap = OpenFileMappingA(FILE_MAP_READ, FALSE, HWiNFO_SM2_MAP_NAME);
    if(!filemap)
        return false;

    // Copy the whole area while holding HWiNFO's mutex (it asks to keep it
    // briefly), then read the copy.
    QByteArray data;
    if(const void *view = MapViewOfFile(filemap, FILE_MAP_READ, 0, 0, 0))
    {
        MEMORY_BASIC_INFORMATION info;
        const SIZE_T size = VirtualQuery(view, &info, sizeof(info)) ? info.RegionSize : 0;
        HANDLE mutex = OpenMutexA(SYNCHRONIZE, FALSE, HWiNFO_SM2_MUTEX_NAME);
        const bool locked = mutex && WaitForSingleObject(mutex, 100) == WAIT_OBJECT_0;
        if(size <= 64 * 1024 * 1024)
            data = QByteArray(static_cast<const char *>(view), int(size));
        if(locked)
            ReleaseMutex(mutex);
        if(mutex)
            CloseHandle(mutex);
        UnmapViewOfFile(view);
    }
    CloseHandle(filemap);

    QList<HWiNFOReading> readings;
    switch(parseHWiNFOSM2(data, &readings))
    {
    case HWiNFOStatus::Ok:
        break;
    case HWiNFOStatus::Stopped:
        setDataAvailable(false);
        return true;
    case HWiNFOStatus::BadLayout:
        if(!warned_)
            qWarning() << "LH_Monitoring: HWiNFO shared memory has an unexpected layout";
        warned_ = true;
        setDataAvailable(false);
        return true;
    }
    setDataAvailable(true);

    static const char *const typeNames[] = {
        nullptr, "Temperatures", "Voltages", "Fans", "Currents", "Powers", "Clocks", "Usages", "Others"
    };
    QSet<QString> aggregated;   // "type\nsensor" of temperatures and usages
    for(const HWiNFOReading &reading : std::as_const(readings))
    {
        const QString typeName = typeNames[reading.type];
        updateReading(typeName, reading.sensor, reading.label, reading.unit, reading.value);
        if(reading.type == HWiNFO_SM2_TEMPERATURE || reading.type == HWiNFO_SM2_USAGE)
            aggregated.insert(typeName + '\n' + reading.sensor);
    }
    for(const QString &key : std::as_const(aggregated))
        updateAggregates(key.section('\n', 0, 0), key.section('\n', 1));
    return true;
#endif
}

// HWiNFO before version 5 ("HWiNFO_SENS_SM", layout version 3).
bool LH_MonitoringSource_HWiNFO::updateFromLegacy()
{
#ifndef Q_OS_WIN
    return false;
#else
    bool resultVal = false;
    const char* mapname  = HWiNFO_SENSORS_MAP_FILE_NAME;

    HANDLE filemap = OpenFileMappingA(FILE_MAP_READ, FALSE, mapname);
    setDataAvailable(filemap != NULL);
    if(dataAvailable())
    {
        HWiNFO_SENSORS_SHARED_MEM* hwinfoMemory = (HWiNFO_SENSORS_SHARED_MEM*)MapViewOfFile(filemap, FILE_MAP_READ, 0, 0, sizeof(HWiNFO_SENSORS_SHARED_MEM));

        if (hwinfoMemory) {
            if(hwinfoMemory->header.dwVersion!=3)
            {
                if(!warned_)
                    qWarning() << "LH_Monitoring: HWiNFO version is incompatible.";
                warned_ = true;
            }
            else
            {
                for (uint i=0; i<HWiNFO_MAX_SENSORS; i++)
                {
                    HWiNFO_SENSORS_SENSOR_ENTRY &hwinfoSensor = hwinfoMemory->Sensors[i];
                    const QString sensorName = QString::fromLocal8Bit(hwinfoString(hwinfoSensor.szSensorName, HWiNFO_SENSORS_STRING_LEN));
                    if(sensorName.isEmpty() || !hwinfoSensor.fValid)
                        break;
                    updateReadingListValues(sensorName, "Temperatures", hwinfoSensor.Temperatures, HWiNFO_MAX_TEMPERATURES, true);
                    updateReadingListValues(sensorName, "Voltages", hwinfoSensor.Voltages, HWiNFO_MAX_VOLTAGES);
                    updateReadingListValues(sensorName, "Fans", hwinfoSensor.Fans, HWiNFO_MAX_FANS);
                    updateReadingListValues(sensorName, "Currents", hwinfoSensor.Currents, HWiNFO_MAX_CURRENTS);
                    updateReadingListValues(sensorName, "Powers", hwinfoSensor.Powers, HWiNFO_MAX_POWERS);
                    updateReadingListValues(sensorName, "Clocks", hwinfoSensor.Clocks, HWiNFO_MAX_CLOCKS);
                    updateReadingListValues(sensorName, "Usages", hwinfoSensor.Usages, HWiNFO_MAX_USAGES, true);
                    updateReadingListValues(sensorName, "Others", hwinfoSensor.Others, HWiNFO_MAX_OTHER);
                }
                resultVal = true;
            }
            UnmapViewOfFile(hwinfoMemory);
        }
        CloseHandle(filemap);
    }

    return resultVal;
#endif
}

void LH_MonitoringSource_HWiNFO::updateReading(const QString &typeName, const QString &sensorName, const QString &label, const QString &unit, double value)
{
    if(unit == "Yes/No")
        updateValue(typeName, sensorName, label, (value == 0? "No": "Yes"));
    else
        updateValue(typeName, sensorName, label, float(value), SensorDefinition(unit));
}

void LH_MonitoringSource_HWiNFO::updateReadingListValues(QString sensorName, QString typeName, HWiNFO_SENSORS_READING_LIST* items, int length, bool aggregate)
{
    for(int j=0; j<length; j++)
    {
        if( items[j].fValid )
            updateReading(typeName, sensorName,
                          QString::fromLocal8Bit(hwinfoString(items[j].szLabel, HWiNFO_SENSORS_STRING_LEN)),
                          QString::fromLocal8Bit(hwinfoString(items[j].szUnit, int(sizeof(items[j].szUnit)))),
                          items[j].Value);
    }
    if(aggregate)
        updateAggregates(typeName, sensorName);
}
