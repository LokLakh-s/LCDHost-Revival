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

#include <QtTest>
#include <cstddef>
#include <cstring>

namespace {

struct Sensor { QByteArray original, user, utf8; };
struct Reading { quint32 type; quint32 sensor; QByteArray label, unit, labelUtf8, unitUtf8; double value; };

void put(char *field, int size, const QByteArray &text)
{
    memcpy(field, text.constData(), size_t(qMin(size, int(text.size()))));
}

// Builds a shared memory area the way HWiNFO lays it out. sensorSize and
// readingSize are the element sizes it announces: shorter for version 1,
// longer for a future version.
QByteArray area(quint32 version, const QList<Sensor> &sensors, const QList<Reading> &readings,
                quint32 sensorSize = sizeof(HWiNFO_SM2_Sensor),
                quint32 readingSize = sizeof(HWiNFO_SM2_Reading))
{
    HWiNFO_SM2_Header header = {};
    header.signature = HWiNFO_SM2_SIGNATURE;
    header.version = version;
    header.sensorOffset = sizeof(header) + 4; // HWiNFO adds fields over time
    header.sensorSize = sensorSize;
    header.sensorCount = quint32(sensors.size());
    header.readingOffset = header.sensorOffset + sensorSize * header.sensorCount;
    header.readingSize = readingSize;
    header.readingCount = quint32(readings.size());

    QByteArray data(int(header.readingOffset + readingSize * header.readingCount), '\0');
    memcpy(data.data(), &header, sizeof(header));
    for(int i = 0; i < sensors.size(); ++i)
    {
        HWiNFO_SM2_Sensor element = {};
        element.id = 0xF000u + quint32(i);
        put(element.nameOriginal, HWiNFO_SM2_STRING_LEN, sensors[i].original);
        put(element.nameUser, HWiNFO_SM2_STRING_LEN, sensors[i].user);
        put(element.nameUserUtf8, HWiNFO_SM2_STRING_LEN, sensors[i].utf8);
        memcpy(data.data() + header.sensorOffset + quint32(i) * sensorSize, &element,
               qMin<size_t>(sensorSize, sizeof(element)));
    }
    for(int i = 0; i < readings.size(); ++i)
    {
        HWiNFO_SM2_Reading element = {};
        element.type = readings[i].type;
        element.sensorIndex = readings[i].sensor;
        element.id = quint32(i);
        put(element.labelOriginal, HWiNFO_SM2_STRING_LEN, "original label");
        put(element.labelUser, HWiNFO_SM2_STRING_LEN, readings[i].label);
        put(element.unit, HWiNFO_SM2_UNIT_LEN, readings[i].unit);
        put(element.labelUserUtf8, HWiNFO_SM2_STRING_LEN, readings[i].labelUtf8);
        put(element.unitUtf8, HWiNFO_SM2_UNIT_LEN, readings[i].unitUtf8);
        element.value = readings[i].value;
        memcpy(data.data() + header.readingOffset + quint32(i) * readingSize, &element,
               qMin<size_t>(readingSize, sizeof(element)));
    }
    return data;
}

const QList<Sensor> twoSensors = {
    { "CPU [#0]: AMD Ryzen 7", "CPU [#0]: AMD Ryzen 7", "CPU [#0]: AMD Ryzen 7" },
    { "GPU [#0]: NVIDIA", "My graphics card", "Ma carte graphique" },
};

} // namespace

class tst_HWiNFO : public QObject
{
    Q_OBJECT

private slots:
    void version2();
    void version1();
    void longerElements();
    void skipsInvalidReadings();
    void unterminatedStrings();
    void stopped();
    void badLayout_data();
    void badLayout();
};

void tst_HWiNFO::version2()
{
    const QByteArray data = area(2, twoSensors, {
        { HWiNFO_SM2_TEMPERATURE, 0, "Temperature", "\xB0" "C", "Temp\xC3\xA9rature", "\xC2\xB0" "C", 54.5 },
        { HWiNFO_SM2_USAGE, 0, "Total CPU Usage", "%", "Total CPU Usage", "%", 12 },
        { HWiNFO_SM2_FAN, 1, "GPU Fan", "RPM", "Ventilateur", "RPM", 1450 },
        { HWiNFO_SM2_OTHER, 1, "Throttling", "Yes/No", "Throttling", "Yes/No", 0 },
    });
    QList<HWiNFOReading> readings;
    QCOMPARE(parseHWiNFOSM2(data, &readings), HWiNFOStatus::Ok);
    QCOMPARE(readings.size(), 4);
    QCOMPARE(readings[0].type, int(HWiNFO_SM2_TEMPERATURE));
    QCOMPARE(readings[0].sensor, QString("CPU [#0]: AMD Ryzen 7"));
    QCOMPARE(readings[0].label, QString::fromUtf8("Temp\xC3\xA9rature"));
    QCOMPARE(readings[0].unit, QString::fromUtf8("\xC2\xB0" "C"));
    QCOMPARE(readings[0].value, 54.5);
    QCOMPARE(readings[1].type, int(HWiNFO_SM2_USAGE));
    QCOMPARE(readings[2].sensor, QString("Ma carte graphique"));
    QCOMPARE(readings[2].label, QString("Ventilateur"));
    QCOMPARE(readings[2].value, 1450.0);
    QCOMPARE(readings[3].unit, QString("Yes/No"));
}

// Before HWiNFO 7.33: no UTF-8 names, shorter elements; the user's names are
// used, not the original ones.
void tst_HWiNFO::version1()
{
    const QByteArray data = area(1, twoSensors, {
        { HWiNFO_SM2_VOLTAGE, 1, "GPU Core Voltage", "V", "", "", 0.95 },
    }, offsetof(HWiNFO_SM2_Sensor, nameUserUtf8), offsetof(HWiNFO_SM2_Reading, labelUserUtf8));
    QList<HWiNFOReading> readings;
    QCOMPARE(parseHWiNFOSM2(data, &readings), HWiNFOStatus::Ok);
    QCOMPARE(readings.size(), 1);
    QCOMPARE(readings[0].sensor, QString("My graphics card"));
    QCOMPARE(readings[0].label, QString("GPU Core Voltage"));
    QCOMPARE(readings[0].unit, QString("V"));
    QCOMPARE(readings[0].value, 0.95);
}

// A later version with larger elements: the announced sizes are the stride.
void tst_HWiNFO::longerElements()
{
    const QByteArray data = area(3, twoSensors, {
        { HWiNFO_SM2_CLOCK, 0, "Core 0 Clock", "MHz", "Core 0 Clock", "MHz", 4700 },
        { HWiNFO_SM2_POWER, 1, "GPU Power", "W", "GPU Power", "W", 180 },
    }, sizeof(HWiNFO_SM2_Sensor) + 40, sizeof(HWiNFO_SM2_Reading) + 24);
    QList<HWiNFOReading> readings;
    QCOMPARE(parseHWiNFOSM2(data, &readings), HWiNFOStatus::Ok);
    QCOMPARE(readings.size(), 2);
    QCOMPARE(readings[1].sensor, QString("Ma carte graphique"));
    QCOMPARE(readings[1].label, QString("GPU Power"));
    QCOMPARE(readings[1].value, 180.0);
}

void tst_HWiNFO::skipsInvalidReadings()
{
    const QByteArray data = area(2, twoSensors, {
        { HWiNFO_SM2_NONE, 0, "None", "", "None", "", 1 },
        { 42, 0, "Unknown type", "", "Unknown type", "", 2 },
        { HWiNFO_SM2_TEMPERATURE, 7, "No such sensor", "", "No such sensor", "", 3 },
        { HWiNFO_SM2_CURRENT, 1, "GPU Current", "A", "GPU Current", "A", 4 },
    });
    QList<HWiNFOReading> readings;
    QCOMPARE(parseHWiNFOSM2(data, &readings), HWiNFOStatus::Ok);
    QCOMPARE(readings.size(), 1);
    QCOMPARE(readings[0].label, QString("GPU Current"));
}

void tst_HWiNFO::unterminatedStrings()
{
    const QByteArray longLabel(HWiNFO_SM2_STRING_LEN, 'x');
    const QByteArray longUnit(HWiNFO_SM2_UNIT_LEN, 'u');
    const QByteArray data = area(2, twoSensors, {
        { HWiNFO_SM2_OTHER, 0, longLabel, longUnit, longLabel, longUnit, 1 },
    });
    QList<HWiNFOReading> readings;
    QCOMPARE(parseHWiNFOSM2(data, &readings), HWiNFOStatus::Ok);
    QCOMPARE(readings.size(), 1);
    QCOMPARE(readings[0].label, QString(longLabel));
    QCOMPARE(readings[0].unit, QString(longUnit));
}

void tst_HWiNFO::stopped()
{
    QByteArray data = area(2, twoSensors, {});
    memcpy(data.data(), "DEAD", 4);
    QList<HWiNFOReading> readings;
    QCOMPARE(parseHWiNFOSM2(data, &readings), HWiNFOStatus::Stopped);
}

void tst_HWiNFO::badLayout_data()
{
    QTest::addColumn<QByteArray>("data");
    const QList<Reading> one = { { HWiNFO_SM2_FAN, 0, "Fan", "RPM", "Fan", "RPM", 900 } };
    QTest::newRow("empty") << QByteArray();
    QTest::newRow("header only, cut") << area(2, twoSensors, one).left(20);
    QTest::newRow("readings cut") << area(2, twoSensors, one).chopped(8);
    QTest::newRow("sensor too short") << area(2, twoSensors, one, 40);
    QTest::newRow("reading too short") << area(2, twoSensors, one, sizeof(HWiNFO_SM2_Sensor), 100);

    QByteArray huge = area(2, twoSensors, one);
    HWiNFO_SM2_Header header;
    memcpy(&header, huge.constData(), sizeof(header));
    header.readingCount = 0x40000000u; // offset + size * count overflows 32 bits
    memcpy(huge.data(), &header, sizeof(header));
    QTest::newRow("count overflows") << huge;
}

void tst_HWiNFO::badLayout()
{
    QFETCH(QByteArray, data);
    QList<HWiNFOReading> readings;
    QCOMPARE(parseHWiNFOSM2(data, &readings), HWiNFOStatus::BadLayout);
    QVERIFY(readings.isEmpty());
}

QTEST_GUILESS_MAIN(tst_HWiNFO)
#include "tst_hwinfo.moc"
