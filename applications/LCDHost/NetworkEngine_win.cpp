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

// ws2tcpip.h before iphlpapi.h: netioapi.h declares MIB_IF_ROW2 and
// GetIfTable2() only once ws2ipdef.h is in.
#include <winsock2.h>
#include <ws2tcpip.h>
#include <windows.h>
#include <iphlpapi.h>

#include <QDateTime>

#include "NetworkEngine_win.h"

// The interfaces offered in the settings: neither loopback nor the filter
// drivers that repeat the counters of their adapter, and only the virtual
// ones (VPN, virtual switches) that are up.
static bool isListed( const MIB_IF_ROW2 &row )
{
    return row.Type != IF_TYPE_SOFTWARE_LOOPBACK
        && !row.InterfaceAndOperStatusFlags.FilterInterface
        && ( row.InterfaceAndOperStatusFlags.HardwareInterface || row.OperStatus == IfOperStatusUp );
}

void NetworkEngine_win::sample( lh_netdata *data, QString adapter )
{
    if( data == NULL ) return;

    data->when = QDateTime::currentMSecsSinceEpoch();
    data->device = 0;
    data->in = 0;
    data->out = 0;

    MIB_IF_TABLE2 *table = NULL;
    if( GetIfTable2( &table ) != NO_ERROR ) return;
    for( ULONG i = 0; i < table->NumEntries; ++i )
    {
        const MIB_IF_ROW2 &row = table->Table[i];
        if( !isListed( row ) ) continue;
        // All available: the hardware adapters only, since the traffic of
        // a VPN or a virtual switch also goes through one of them.
        const bool counted = adapter.isEmpty()
                ? bool( row.InterfaceAndOperStatusFlags.HardwareInterface )
                : adapter == QString::fromWCharArray( row.Description );
        if( !counted ) continue;
        if( !adapter.isEmpty() ) data->device = row.InterfaceIndex;
        data->in += qint64( row.InOctets );
        data->out += qint64( row.OutOctets );
    }
    FreeMibTable( table );
}

QStringList NetworkEngine_win::list() const
{
    QStringList names;
    MIB_IF_TABLE2 *table = NULL;
    if( GetIfTable2( &table ) != NO_ERROR ) return names;
    for( ULONG i = 0; i < table->NumEntries; ++i )
        if( isListed( table->Table[i] ) )
            names.append( QString::fromWCharArray( table->Table[i].Description ) );
    FreeMibTable( table );
    return names;
}
