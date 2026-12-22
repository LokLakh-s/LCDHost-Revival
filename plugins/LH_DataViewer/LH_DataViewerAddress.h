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

#ifndef LH_DATAVIEWERADDRESS_H
#define LH_DATAVIEWERADDRESS_H

#include <QString>
#include <cctype>

// Addresses in the memory of another program, which can be 32 or 64-bit.
namespace DataViewerAddress {

// Reads a hexadecimal number with or without "0x", and ignores what follows
// it, like the "%x" of scanf that map files were written for; a leading "-"
// negates it. Returns 0 when there is no number.
inline quint64 parseHex(const QString &text)
{
    QString s = text.trimmed();
    bool negative = false;
    if(s.startsWith('-'))
    {
        negative = true;
        s.remove(0, 1);
    }
    if(s.startsWith("0x", Qt::CaseInsensitive))
        s.remove(0, 2);
    int digits = 0;
    while(digits < s.size() && digits < 16 && isxdigit(s.at(digits).toLatin1()))
        ++digits;
    const quint64 value = s.left(digits).toULongLong(nullptr, 16);
    return negative ? quint64(0) - value : value;
}

// Adds an offset of a pointer chain. Offsets are 32-bit and may be negative
// ("-10" or "FFFFFFF0"); in a 32-bit program, addresses wrap around at 4 GB.
inline quint64 applyOffset(quint64 address, quint32 offset, int pointerSize)
{
    address += quint64(qint64(qint32(offset)));
    if(pointerSize == 4)
        address &= 0xFFFFFFFFu;
    return address;
}

} // namespace DataViewerAddress

#endif // LH_DATAVIEWERADDRESS_H
