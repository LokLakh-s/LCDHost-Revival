lh_add_plugin(LH_Lg320x240
    SOURCES
        ../LgCommon/LgUdevSetup.cpp ../LgCommon/LgUdevSetup.h
        G19Keys.cpp G19Keys.h LH_Lg320x240.cpp LH_Lg320x240.h
        LogitechG19.cpp LogitechG19.h
    INCLUDES ../LgCommon
    LIBS lh_hid
    DEFINES LG320x240_LIBRARY)

# Upstream libusb 1.0. Linux and macOS: pkg-config "libusb-1.0". Windows:
# LIBUSB_DIR (CMake or environment variable) points to an extracted official
# binary release (https://github.com/libusb/libusb/releases); its DLL is
# copied next to the executables.
if(WIN32)
    lh_dependency_dir(LIBUSB_DIR)
    if(NOT EXISTS "${LIBUSB_DIR}/include/libusb.h")
        message(FATAL_ERROR "Set LIBUSB_DIR to an extracted libusb binary release, see README.md")
    endif()
    target_include_directories(LH_Lg320x240 PRIVATE "${LIBUSB_DIR}/include")
    target_link_libraries(LH_Lg320x240 PRIVATE
        "${LIBUSB_DIR}/VS2022/MS64/dll/libusb-1.0.lib"
        # ShellExecuteExW, to start the elevated driver installer.
        shell32)
    lh_copy_dll("${LIBUSB_DIR}/VS2022/MS64/dll/libusb-1.0.dll")
else()
    find_package(PkgConfig REQUIRED)
    pkg_check_modules(LIBUSB REQUIRED IMPORTED_TARGET libusb-1.0)
    target_link_libraries(LH_Lg320x240 PRIVATE PkgConfig::LIBUSB)
endif()
