# HID devices for LCDHost and the device plugins, through hidapi.
add_library(lh_hid SHARED
    LH_HidWorker.cpp LH_HidWorker.h
    LH_HidDevice.cpp LH_HidDevice.h
    LH_HidReportInfo.cpp LH_HidReportInfo.h
    LH_HidRequest.cpp LH_HidRequest.h
    LH_HidPublisher.cpp LH_HidPublisher.h
    LH_HidThread.cpp LH_HidThread.h
    LH_UdevRules.cpp LH_UdevRules.h
    # The udev rules, for LH_UdevRules.
    lh_hid.qrc
)
if(NOT APPLE)
    set_target_properties(lh_hid PROPERTIES VERSION 1.0.0 SOVERSION 1)
endif()
target_compile_definitions(lh_hid PRIVATE LH_HID_LIBRARY)
target_include_directories(lh_hid PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}")
target_link_libraries(lh_hid PUBLIC Qt6::Core)

# Upstream hidapi (https://github.com/libusb/hidapi). Linux: pkg-config
# "hidapi-hidraw"; macOS: "hidapi". Windows: HIDAPI_DIR (CMake or
# environment variable) points to an extracted hidapi-win.zip release; its
# DLL is copied next to the executables.
if(WIN32)
    lh_dependency_dir(HIDAPI_DIR)
    if(NOT EXISTS "${HIDAPI_DIR}/include/hidapi.h")
        message(FATAL_ERROR "Set HIDAPI_DIR to an extracted hidapi-win.zip release, see README.md")
    endif()
    target_include_directories(lh_hid PRIVATE "${HIDAPI_DIR}/include")
    target_link_libraries(lh_hid PRIVATE "${HIDAPI_DIR}/x64/hidapi.lib")
    lh_copy_dll("${HIDAPI_DIR}/x64/hidapi.dll")
else()
    find_package(PkgConfig REQUIRED)
    if(APPLE)
        pkg_check_modules(HIDAPI REQUIRED IMPORTED_TARGET hidapi)
    else()
        pkg_check_modules(HIDAPI REQUIRED IMPORTED_TARGET hidapi-hidraw)
    endif()
    target_link_libraries(lh_hid PRIVATE PkgConfig::HIDAPI)
endif()
