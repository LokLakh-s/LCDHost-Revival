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

#include "MemoryEngine_mac.h"

#include <sys/types.h>
#include <sys/sysctl.h>
#include <mach/mach.h>
#include <mach/mach_host.h>
#include <mach/vm_statistics.h>

// Used memory as Activity Monitor counts it: app memory (internal pages that
// are not purgeable), wired memory and compressed memory. The swap comes
// from vm.swapusage.
void MemoryEngine_mac::sample( lh_memdata *p_memdata ) const
{
    if( p_memdata == NULL ) return;

    quint64 tot_phys = 0;
    size_t len = sizeof(tot_phys);
    if( sysctlbyname( "hw.memsize", &tot_phys, &len, NULL, 0 ) != 0 ) return;

    vm_size_t pagesize = 0;
    vm_statistics64_data_t vmstat;
    mach_msg_type_number_t vmstat_count = HOST_VM_INFO64_COUNT;
    quint64 used_phys = 0;
    if( host_page_size( mach_host_self(), &pagesize ) == KERN_SUCCESS &&
        host_statistics64( mach_host_self(), HOST_VM_INFO64, (host_info64_t) &vmstat, &vmstat_count ) == KERN_SUCCESS )
    {
        quint64 pages = quint64(vmstat.internal_page_count) + vmstat.wire_count + vmstat.compressor_page_count;
        pages -= qMin(pages, quint64(vmstat.purgeable_count));
        used_phys = qMin(pages * pagesize, tot_phys);
    }

    p_memdata->tot_phys = qint64(tot_phys);
    p_memdata->free_phys = qint64(tot_phys - used_phys);

    struct xsw_usage swap;
    len = sizeof(swap);
    if( sysctlbyname( "vm.swapusage", &swap, &len, NULL, 0 ) == 0 )
    {
        p_memdata->tot_virt = qint64(swap.xsu_total);
        p_memdata->free_virt = qint64(swap.xsu_avail);
    }
}
