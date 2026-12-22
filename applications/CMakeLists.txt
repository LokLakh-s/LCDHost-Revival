add_subdirectory(lh_hid)
add_subdirectory(LCDHost)

# The G19 driver installer needs libwdi, see README.md.
if(WIN32)
    lh_dependency_dir(LIBWDI_DIR)
    if(LIBWDI_DIR)
        add_subdirectory(LCDHostDriverSetup)
    else()
        message(STATUS "LIBWDI_DIR is not set: LCDHostDriverSetup (G19 driver installer) is not built")
    endif()
endif()
