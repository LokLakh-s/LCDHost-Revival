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


#include <QNetworkInterface>
#include <QList>
#include <QDateTime>
#include <QDebug>
#include "NetworkEngine_mac.h"

#include <errno.h>
#include <string.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <sys/sysctl.h>
#include <net/if.h>
#include <net/if_types.h>
#include <net/route.h>

NetworkEngine_mac::NetworkEngine_mac()
{
}

// The byte counters of the adapter named filter or, if it is empty, of every
// Ethernet and Wi-Fi adapter (VPN tunnels and bridges repeat their traffic);
// of the other interfaces but loopback when there are none.
void NetworkEngine_mac::sample( lh_netdata *data, QString filter )
{
    if( data == NULL ) return;

    int mib[] = { CTL_NET, PF_ROUTE, 0, 0, NET_RT_IFLIST2, 0 };
    size_t len = 0;
    if( sysctl(mib, 6, NULL, &len, NULL, 0) < 0 )
    {
        qDebug() << "NetworkEngine_mac: sysctl:" << strerror(errno);
        return;
    }
    QByteArray buf(int(len), 0);
    if( sysctl(mib, 6, buf.data(), &len, NULL, 0) < 0 )
    {
        qDebug() << "NetworkEngine_mac: sysctl:" << strerror(errno);
        return;
    }

    const QByteArray adapter = filter.toUtf8();
    qint64 hw_in = 0, hw_out = 0, other_in = 0, other_out = 0;
    bool hw_found = false;

    data->when = QDateTime::currentMSecsSinceEpoch();
    data->device = 0;
    data->in = 0;
    data->out = 0;

    for( const char *next = buf.constData(), *lim = next + len; next < lim; )
    {
        const struct if_msghdr *ifm = reinterpret_cast<const struct if_msghdr *>(next);
        if( ifm->ifm_msglen == 0 ) break;
        next += ifm->ifm_msglen;
        if( ifm->ifm_type != RTM_IFINFO2 ) continue;

        const struct if_msghdr2 *if2m = reinterpret_cast<const struct if_msghdr2 *>(ifm);
        const qint64 in = qint64(if2m->ifm_data.ifi_ibytes);
        const qint64 out = qint64(if2m->ifm_data.ifi_obytes);
        char name[IF_NAMESIZE] = { 0 };
        if_indextoname(if2m->ifm_index, name);

        if( !adapter.isEmpty() )
        {
            if( adapter == name )
            {
                data->device = list().indexOf(filter) + 1;
                data->in += in;
                data->out += out;
            }
        }
        else if( if2m->ifm_data.ifi_type == IFT_ETHER )
        {
            hw_found = true;
            hw_in += in;
            hw_out += out;
        }
        else if( if2m->ifm_data.ifi_type != IFT_LOOP )
        {
            other_in += in;
            other_out += out;
        }
    }

    if( adapter.isEmpty() )
    {
        data->in = hw_found ? hw_in : other_in;
        data->out = hw_found ? hw_out : other_out;
    }
}

QStringList NetworkEngine_mac::list()
{
    QStringList list;
    for( const QNetworkInterface &i : QNetworkInterface::allInterfaces() )
        list.append( i.name() );
    return list;
}
