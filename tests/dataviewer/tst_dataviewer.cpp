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

#include "LH_DataViewerAddress.h"

#include <QtTest>

using namespace DataViewerAddress;

class tst_DataViewer : public QObject
{
    Q_OBJECT

private slots:
    void parseHex_data();
    void parseHex();
    void applyOffset_data();
    void applyOffset();
};

void tst_DataViewer::parseHex_data()
{
    QTest::addColumn<QString>("text");
    QTest::addColumn<quint64>("value");
    QTest::newRow("plain") << "1A2B" << Q_UINT64_C(0x1A2B);
    QTest::newRow("prefix") << "0x00ff" << Q_UINT64_C(0xFF);
    QTest::newRow("spaces and text after") << "  7f0 ; comment" << Q_UINT64_C(0x7F0);
    QTest::newRow("64-bit") << "7FF6A0B21234" << Q_UINT64_C(0x7FF6A0B21234);
    QTest::newRow("negative") << "-10" << Q_UINT64_C(0xFFFFFFFFFFFFFFF0);
    QTest::newRow("not a number") << "zz" << Q_UINT64_C(0);
    QTest::newRow("empty") << "" << Q_UINT64_C(0);
}

void tst_DataViewer::parseHex()
{
    QFETCH(QString, text);
    QFETCH(quint64, value);
    QCOMPARE(DataViewerAddress::parseHex(text), value);
}

void tst_DataViewer::applyOffset_data()
{
    QTest::addColumn<quint64>("address");
    QTest::addColumn<quint32>("offset");
    QTest::addColumn<int>("pointerSize");
    QTest::addColumn<quint64>("result");
    QTest::newRow("32-bit") << Q_UINT64_C(0x00401000) << quint32(0x20) << 4 << Q_UINT64_C(0x00401020);
    QTest::newRow("32-bit negative") << Q_UINT64_C(0x00401000) << quint32(0xFFFFFFF0) << 4 << Q_UINT64_C(0x00400FF0);
    QTest::newRow("32-bit wraps") << Q_UINT64_C(0xFFFFFFF0) << quint32(0x20) << 4 << Q_UINT64_C(0x10);
    QTest::newRow("64-bit above 4 GB") << Q_UINT64_C(0x7FF6A0B20000) << quint32(0x1234) << 8 << Q_UINT64_C(0x7FF6A0B21234);
    QTest::newRow("64-bit negative") << Q_UINT64_C(0x1F0001000) << quint32(0xFFFFFFF0) << 8 << Q_UINT64_C(0x1F0000FF0);
    // A "-10" offset of a map file, as parseHex reads it.
    QTest::newRow("64-bit -10") << Q_UINT64_C(0x200000000) << quint32(DataViewerAddress::parseHex("-10")) << 8 << Q_UINT64_C(0x1FFFFFFF0);
}

void tst_DataViewer::applyOffset()
{
    QFETCH(quint64, address);
    QFETCH(quint32, offset);
    QFETCH(int, pointerSize);
    QFETCH(quint64, result);
    QCOMPARE(DataViewerAddress::applyOffset(address, offset, pointerSize), result);
}

QTEST_GUILESS_MAIN(tst_DataViewer)
#include "tst_dataviewer.moc"
