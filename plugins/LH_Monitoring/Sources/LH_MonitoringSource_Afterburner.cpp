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

#include "LH_MonitoringSource_Afterburner.h"
#include "LH_MonitoringTypes_Afterburner.h"
#include <QRegularExpression>
#include <QSharedMemory>

LH_MonitoringSource_Afterburner::LH_MonitoringSource_Afterburner(LH_QtObject *parent): LH_MonitoringSource(parent, "MSI Afterburner") {}


bool LH_MonitoringSource_Afterburner::doUpdate()
{
#ifndef Q_OS_WIN
    return false;
#else
    bool resultVal = false;

    HANDLE filemap = OpenFileMappingA(FILE_MAP_READ, FALSE, "MAHMSharedMemory");
    setDataAvailable(filemap != NULL);
    if(dataAvailable())
    {
        MAHM_SHARED_MEMORY_HEADER* MAHMHeader = (MAHM_SHARED_MEMORY_HEADER*)MapViewOfFile(filemap, FILE_MAP_READ, 0, 0, 0);

        if (MAHMHeader)
        {
            // Entries must lie inside the mapped area; older versions have
            // shorter entries (dwEntrySize), newer ones longer.
            MEMORY_BASIC_INFORMATION info;
            const quint64 size = VirtualQuery(MAHMHeader, &info, sizeof(info)) ? info.RegionSize : 0;
            const bool valid = size >= sizeof(MAHM_SHARED_MEMORY_HEADER) &&
                    MAHMHeader->dwSignature == 0x4D41484D && // 'MAHM'
                    MAHMHeader->dwEntrySize >= sizeof(MAHM_SHARED_MEMORY_ENTRY) &&
                    quint64(MAHMHeader->dwHeaderSize) + quint64(MAHMHeader->dwNumEntries) * MAHMHeader->dwEntrySize <= size;
            if (MAHMHeader->dwSignature == 0xDEAD)
                qDebug() << "LH_MonitoringSource_Afterburner: Shared memory has been terminated; try again later.";
            else if (!valid)
                qDebug() << "LH_MonitoringSource_Afterburner: Shared memory has an unexpected layout.";
            else
            {
                QRegularExpression rx = QRegularExpression("([^0-9]*)([0-9]+)(.*)");
                QRegularExpressionMatch rxMatch;
                for (uint i=0; i<MAHMHeader->dwNumEntries; i++)
                {
                    MAHM_SHARED_MEMORY_ENTRY* MAHMMemory = (MAHM_SHARED_MEMORY_ENTRY*)((uchar*)MAHMHeader + MAHMHeader->dwHeaderSize + i * MAHMHeader->dwEntrySize);
                    QString sensorName = QString::fromLocal8Bit(MAHMMemory->szSrcName, qsizetype(qstrnlen(MAHMMemory->szSrcName, MAX_PATH)));
                    QString sensorGroup = ((rxMatch = rx.match(reverse(sensorName))).hasMatch()? reverse(rxMatch.captured(3)) + reverse(rxMatch.captured(1)) : sensorName);

                    SensorDefinition def = SensorDefinition( QString::fromLocal8Bit(MAHMMemory->szSrcUnits, qsizetype(qstrnlen(MAHMMemory->szSrcUnits, MAX_PATH))), MAHMMemory->minLimit, MAHMMemory->maxLimit );
                    updateValue(sensorGroup,"",sensorName,(qreal)MAHMMemory->data, def);
                }
                foreach(SensorType type, sensors_)
                    foreach(SensorGroup group, type.groups)
                        updateAggregates(type.name, group.name);
                resultVal = true;
            }
            UnmapViewOfFile(MAHMHeader);
        }
        CloseHandle(filemap);
    }

    return resultVal;
#endif
}
