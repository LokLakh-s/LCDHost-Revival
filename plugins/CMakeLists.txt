# Plugins that others link to come first.
add_subdirectory(LH_Image)
add_subdirectory(LH_Text)
add_subdirectory(LH_Decor)
add_subdirectory(LH_Bar)
add_subdirectory(LH_Dial)
add_subdirectory(LH_Graph)

add_subdirectory(LH_Lg160x43)
add_subdirectory(LH_Lg320x240)
add_subdirectory(LH_LgBacklight)
add_subdirectory(LH_Mailcount)
add_subdirectory(LH_NetworkDisplay)
add_subdirectory(LH_NowPlaying)
add_subdirectory(LH_TS3)
add_subdirectory(LH_UsbDisplay)
add_subdirectory(LH_VirtualLCD)
add_subdirectory(LH_Weather)
add_subdirectory(LH_WebKit)

add_subdirectory(LH_ColorSwatch)
add_subdirectory(LH_Cursor)
add_subdirectory(LH_DataViewer)
add_subdirectory(LH_Logic)

if(WIN32)
    add_subdirectory(LH_DriveStats)
    add_subdirectory(LH_LCoreReboot)
    add_subdirectory(LH_Monitoring)

    # Optional: the LCD plugin that goes through Logitech Gaming Software
    # needs your own copy of the proprietary Logitech LCD SDK, see README.md.
    lh_dependency_dir(LGLCD_SDK_DIR)
    if(LGLCD_SDK_DIR)
        add_subdirectory(LH_LgLcdMan)
    else()
        message(STATUS "LGLCD_SDK_DIR is not set: LH_LgLcdMan (Logitech LCD SDK plugin) is not built")
    endif()
endif()
