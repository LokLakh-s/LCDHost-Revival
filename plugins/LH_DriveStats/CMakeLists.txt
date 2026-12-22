include(../LH_Monitoring/MonitoringCommon.cmake)

lh_add_plugin(LH_DriveStats
    SOURCES
        ${LH_MONITORING_COMMON_SOURCES}
        LH_QtPlugin_DriveStats.cpp LH_QtPlugin_DriveStats.h
        LH_MonitoringTypes_DriveStats.h
        LH_MonitoringSource_DriveStats.cpp LH_MonitoringSource_DriveStats.h
    DEFINES LH_DRIVESTATS_LIBRARY VERSION=2.00
        "COMMON_OBJECT_NAME=Drive Performance" "MONITORING_FOLDER=System/Drives")
lh_monitoring_common(LH_DriveStats)
