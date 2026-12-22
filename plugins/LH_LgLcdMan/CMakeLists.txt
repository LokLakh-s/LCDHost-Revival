# Needs LGLCD_SDK_DIR, the folder of your Logitech LCD SDK files.
lh_add_plugin(LH_LgLcdMan
    SOURCES
        LH_LgLcdMan.cpp LH_LgLcdMan.h LogitechDevice.cpp LogitechDevice.h
        EventLgLcdNotification.h EventLgLcdButton.h
        LH_LgLcdLegacyThread.cpp LH_LgLcdLegacyThread.h
        LH_LgLcdCallbackThread.cpp LH_LgLcdCallbackThread.h
        LH_LgLcdThread.cpp LH_LgLcdThread.h
        LgLcdManResources.qrc
    INCLUDES "${LGLCD_SDK_DIR}"
    DEFINES LGLCDMAN_LIBRARY)
if(NOT EXISTS "${LGLCD_SDK_DIR}/lglcd.h")
    message(FATAL_ERROR "lglcd.h not found in LGLCD_SDK_DIR (${LGLCD_SDK_DIR})")
endif()
target_link_libraries(LH_LgLcdMan PRIVATE "${LGLCD_SDK_DIR}/lglcd.lib" advapi32)
