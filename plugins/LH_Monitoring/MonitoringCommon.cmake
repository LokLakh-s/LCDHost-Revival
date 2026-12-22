# Shared by the Monitoring and DriveStats plugins: the monitoring objects
# and the base of the data sources.
set(LH_MONITORING_DIR "${CMAKE_CURRENT_LIST_DIR}")
set(LH_MONITORING_COMMON_SOURCES
    ${LH_MONITORING_DIR}/LH_QtMonitoringPlugin.cpp ${LH_MONITORING_DIR}/LH_QtMonitoringPlugin.h
    ${LH_MONITORING_DIR}/Objects/LH_MonitoringObject.cpp ${LH_MONITORING_DIR}/Objects/LH_MonitoringObject.h
    ${LH_MONITORING_DIR}/Objects/LH_MonitoringText.cpp ${LH_MONITORING_DIR}/Objects/LH_MonitoringText.h
    ${LH_MONITORING_DIR}/Objects/LH_MonitoringImage.cpp ${LH_MONITORING_DIR}/Objects/LH_MonitoringImage.h
    ${LH_MONITORING_DIR}/Objects/LH_MonitoringGraph.cpp ${LH_MONITORING_DIR}/Objects/LH_MonitoringGraph.h
    ${LH_MONITORING_DIR}/Objects/LH_MonitoringDial.cpp ${LH_MONITORING_DIR}/Objects/LH_MonitoringDial.h
    ${LH_MONITORING_DIR}/Objects/LH_MonitoringBar.cpp ${LH_MONITORING_DIR}/Objects/LH_MonitoringBar.h
    ${LH_MONITORING_DIR}/Objects/LH_MonitoringColorSwatch.cpp ${LH_MONITORING_DIR}/Objects/LH_MonitoringColorSwatch.h
    ${LH_MONITORING_DIR}/Sources/LH_MonitoringSources.cpp ${LH_MONITORING_DIR}/Sources/LH_MonitoringSources.h
    ${LH_MONITORING_DIR}/Sources/LH_MonitoringSource.cpp ${LH_MONITORING_DIR}/Sources/LH_MonitoringSource.h
)

# lh_monitoring_common(<target>): the settings both plugins share.
function(lh_monitoring_common target)
    target_compile_definitions(${target} PRIVATE MONITORING_CLASS DATA_CACHE_MAX_POINTS=2048)
    target_include_directories(${target} PRIVATE
        "${LH_MONITORING_DIR}" "${LH_MONITORING_DIR}/Sources" "${LH_MONITORING_DIR}/Objects")
    target_link_libraries(${target} PRIVATE lh_cf lh_datacollection Qt6::Xml
        LH_Image LH_Text LH_Bar LH_Graph LH_Dial LH_Decor LH_ColorSwatch)
endfunction()
