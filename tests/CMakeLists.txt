# Unit tests, built with -DLH_BUILD_TESTS=ON into build/tests. The CI runs
# them; tests/*/run.sh are the scripts that drive a built LCDHost instead.
find_package(Qt6 REQUIRED COMPONENTS Test)

set(SRC "${PROJECT_SOURCE_DIR}")

# lh_add_test(<name> <sources>...): a Qt Test program, outside LCDHost.app.
function(lh_add_test name)
    add_executable(${name} ${ARGN})
    set_target_properties(${name} PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}$<0:>")
    target_link_libraries(${name} PRIVATE Qt6::Core Qt6::Test)
    add_test(NAME ${name} COMMAND ${name})
endfunction()

lh_add_test(tst_dataviewer dataviewer/tst_dataviewer.cpp
    ${SRC}/plugins/LH_DataViewer/LH_DataViewerAddress.h)
target_include_directories(tst_dataviewer PRIVATE ${SRC}/plugins/LH_DataViewer)

lh_add_test(tst_hwinfo hwinfo/tst_hwinfo.cpp
    ${SRC}/plugins/LH_Monitoring/Sources/LH_HWiNFOReader.cpp
    ${SRC}/plugins/LH_Monitoring/Sources/LH_HWiNFOReader.h)
target_include_directories(tst_hwinfo PRIVATE ${SRC}/plugins/LH_Monitoring/Sources)

lh_add_test(tst_rss rss/tst_rss.cpp
    ${SRC}/plugins/LH_WebKit/WebKit_Plugin/LH_RSSParser.cpp
    ${SRC}/plugins/LH_WebKit/WebKit_Plugin/LH_RSSParser.h)
target_include_directories(tst_rss PRIVATE ${SRC}/plugins/LH_WebKit/WebKit_Plugin)

# The reading of the GitHub reply of the update check.
lh_add_test(tst_update update/tst_update.cpp
    ${SRC}/applications/LCDHost/AppUpdateCheck.cpp ${SRC}/applications/LCDHost/AppUpdateCheck.h)
target_include_directories(tst_update PRIVATE ${SRC}/applications/LCDHost)
target_compile_definitions(tst_update PRIVATE VERSION="0.0.0")
target_link_libraries(tst_update PRIVATE Qt6::Network)

# The web server of the Network Display plugin.
lh_add_test(tst_netdisplay netdisplay/tst_netdisplay.cpp
    ${SRC}/plugins/LH_NetworkDisplay/NetworkDisplayServer.cpp
    ${SRC}/plugins/LH_NetworkDisplay/NetworkDisplayServer.h)
target_include_directories(tst_netdisplay PRIVATE ${SRC}/plugins/LH_NetworkDisplay)
target_link_libraries(tst_netdisplay PRIVATE Qt6::Gui Qt6::Network)

# The TeamSpeak 5 and 6 client of the TS3 plugin (Remote Apps), against a
# fake TeamSpeak.
find_package(Qt6 REQUIRED COMPONENTS WebSockets)
lh_add_test(tst_remoteapps ts3/tst_remoteapps.cpp
    ${SRC}/plugins/LH_TS3/LH_TS3_RemoteApps.cpp ${SRC}/plugins/LH_TS3/LH_TS3_RemoteApps.h)
target_include_directories(tst_remoteapps PRIVATE ${SRC}/plugins/LH_TS3)
target_link_libraries(tst_remoteapps PRIVATE Qt6::WebSockets)

# Starts the built WebKitServer headless and checks the pages it draws.
lh_add_test(tst_webkitserver webkit/tst_webkitserver.cpp
    ${SRC}/plugins/LH_WebKit/WebKitCommand.cpp ${SRC}/plugins/LH_WebKit/WebKitCommand.h)
target_include_directories(tst_webkitserver PRIVATE ${SRC}/plugins/LH_WebKit)
target_link_libraries(tst_webkitserver PRIVATE Qt6::Gui Qt6::Network)
set_tests_properties(tst_webkitserver PROPERTIES
    ENVIRONMENT "LH_WEBKITSERVER=$<TARGET_FILE:WebKitServer>")

# The HID layer and the Logitech device models, against hidapi on Linux.
if(NOT WIN32 AND NOT APPLE)
    find_package(PkgConfig REQUIRED)
    pkg_check_modules(HIDAPI REQUIRED IMPORTED_TARGET hidapi-hidraw)
    lh_add_test(tst_hid hid/tst_hid.cpp
        ${SRC}/applications/lh_hid/LH_HidDevice.cpp ${SRC}/applications/lh_hid/LH_HidDevice.h
        ${SRC}/applications/lh_hid/LH_HidPublisher.cpp ${SRC}/applications/lh_hid/LH_HidPublisher.h
        ${SRC}/applications/lh_hid/LH_HidReportInfo.cpp
        ${SRC}/applications/lh_hid/LH_HidRequest.cpp
        ${SRC}/applications/lh_hid/LH_HidThread.cpp ${SRC}/applications/lh_hid/LH_HidThread.h
        ${SRC}/applications/lh_hid/LH_HidWorker.cpp ${SRC}/applications/lh_hid/LH_HidWorker.h
        ${SRC}/applications/lh_hid/LH_UdevRules.cpp ${SRC}/applications/lh_hid/LH_UdevRules.h
        ${SRC}/applications/lh_hid/lh_hid.qrc
        ${SRC}/plugins/LH_Lg160x43/Lg160x43Model.cpp
        ${SRC}/plugins/LH_Lg320x240/G19Keys.cpp)
    target_compile_definitions(tst_hid PRIVATE LH_HID_LIBRARY)
    target_include_directories(tst_hid PRIVATE
        ${SRC}/applications/lh_hid ${SRC}/plugins/LH_Lg160x43 ${SRC}/plugins/LH_Lg320x240)
    target_link_libraries(tst_hid PRIVATE PkgConfig::HIDAPI)
endif()

# The MPRIS reader of Now Playing (Linux), against fake players on a private
# session bus that dbus-run-session starts for the test.
if(NOT WIN32 AND NOT APPLE)
    find_package(Qt6 REQUIRED COMPONENTS DBus)
    add_executable(tst_mpris mpris/tst_mpris.cpp
        ${SRC}/plugins/LH_NowPlaying/Players/SystemMediaSession_mpris.cpp
        ${SRC}/plugins/LH_NowPlaying/Players/SystemMediaSession.h)
    set_target_properties(tst_mpris PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}$<0:>")
    target_include_directories(tst_mpris PRIVATE ${SRC}/plugins/LH_NowPlaying/Players)
    target_link_libraries(tst_mpris PRIVATE Qt6::Core Qt6::Test Qt6::DBus Qt6::Network)
    find_program(DBUS_RUN_SESSION dbus-run-session)
    if(DBUS_RUN_SESSION)
        add_test(NAME tst_mpris COMMAND ${DBUS_RUN_SESSION} -- $<TARGET_FILE:tst_mpris>)
    else()
        message(STATUS "dbus-run-session not found: tst_mpris is built but not run")
    endif()
endif()

# The protocol of the USB Display plugin, against a fake screen at the other
# end of a pseudo-terminal (Linux).
if(NOT WIN32 AND NOT APPLE)
    find_package(Qt6 REQUIRED COMPONENTS SerialPort)
    lh_add_test(tst_turingscreen usbdisplay/tst_turingscreen.cpp
        ${SRC}/plugins/LH_UsbDisplay/TuringScreen.cpp ${SRC}/plugins/LH_UsbDisplay/TuringScreen.h)
    target_include_directories(tst_turingscreen PRIVATE ${SRC}/plugins/LH_UsbDisplay)
    target_link_libraries(tst_turingscreen PRIVATE Qt6::Gui Qt6::SerialPort)
endif()
