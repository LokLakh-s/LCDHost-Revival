include(MonitoringCommon.cmake)

# The names of the classes and the folder of the published values; the
# sources turn them into strings.
lh_add_plugin(LH_Monitoring
    SOURCES
        ${LH_MONITORING_COMMON_SOURCES}
        LH_QtPlugin_Monitoring.cpp LH_QtPlugin_Monitoring.h
        LH_AidaWriter.cpp LH_AidaWriter.h
        Types/LH_MonitoringTypes_Afterburner.h Types/LH_MonitoringTypes_CoreTemp.h
        Types/LH_MonitoringTypes_GPUZ.h Types/LH_MonitoringTypes_HWiNFO.h
        Types/LH_MonitoringTypes_SpeedFan.h
        Sources/LH_MonitoringSource_Afterburner.cpp Sources/LH_MonitoringSource_Afterburner.h
        Sources/LH_MonitoringSource_Aida64.cpp Sources/LH_MonitoringSource_Aida64.h
        Sources/LH_MonitoringSource_CoreTemp.cpp Sources/LH_MonitoringSource_CoreTemp.h
        Sources/LH_MonitoringSource_GPUZ.cpp Sources/LH_MonitoringSource_GPUZ.h
        Sources/LH_MonitoringSource_HWiNFO.cpp Sources/LH_MonitoringSource_HWiNFO.h
        Sources/LH_HWiNFOReader.cpp Sources/LH_HWiNFOReader.h
        Sources/LH_MonitoringSource_SpeedFan.cpp Sources/LH_MonitoringSource_SpeedFan.h
        LH_Monitoring.qrc
    INCLUDES Types
    DEFINES LH_MONITORING_LIBRARY VERSION=3.00
        COMMON_OBJECT_NAME=Monitoring "MONITORING_FOLDER=3rdParty/System Monitoring")
lh_monitoring_common(LH_Monitoring)
