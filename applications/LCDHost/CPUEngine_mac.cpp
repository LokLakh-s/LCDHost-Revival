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


#include <ctime>
#include <cstring>

#include <QDateTime>

#include "CPUEngine_mac.h"

#include <mach/mach.h>
#include <mach/mach_host.h>

CPUEngine_mac::CPUEngine_mac()
{
    natural_t cpu_count = 0;
    processor_info_array_t info = nullptr;
    mach_msg_type_number_t info_count = 0;
    count_ = 1;
    if( host_processor_info( mach_host_self(), PROCESSOR_CPU_LOAD_INFO, &cpu_count,
                             &info, &info_count ) == KERN_SUCCESS )
    {
        count_ = int(cpu_count);
        vm_deallocate( mach_task_self(), (vm_address_t) info,
                       (vm_size_t) (info_count * sizeof(integer_t)) );
    }
}

// The ticks of each core since the system started.
void CPUEngine_mac::sample( int count, lh_cpudata *data )
{
    natural_t cpu_count = 0;
    processor_cpu_load_info_t cpu_load = nullptr;
    mach_msg_type_number_t cpu_msg_count = 0;

    if( data == NULL || count<1 ) return;
    memset( data, 0, sizeof(lh_cpudata)*count );

    if( host_processor_info( mach_host_self(), PROCESSOR_CPU_LOAD_INFO, &cpu_count,
                             (processor_info_array_t *) &cpu_load, &cpu_msg_count ) != KERN_SUCCESS )
        return;

    const qint64 when = QDateTime::currentMSecsSinceEpoch();
    count_ = int(cpu_count);
    for( int n = 0; n < count && n < count_; ++n )
    {
        data[n].when = when;
        data[n].idle = cpu_load[n].cpu_ticks[CPU_STATE_IDLE];
        data[n].work = qint64(cpu_load[n].cpu_ticks[CPU_STATE_USER]) +
                cpu_load[n].cpu_ticks[CPU_STATE_NICE] +
                cpu_load[n].cpu_ticks[CPU_STATE_SYSTEM];
    }

    vm_deallocate( mach_task_self(), (vm_address_t) cpu_load,
                   (vm_size_t) (cpu_msg_count * sizeof(integer_t)) );
}

qreal CPUEngine_mac::selfusage()
{
    return (qreal)clock() / (qreal)CLOCKS_PER_SEC / (qreal)count_;
}
