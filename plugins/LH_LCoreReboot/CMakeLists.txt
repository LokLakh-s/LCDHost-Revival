lh_add_plugin(LH_LCoreReboot
    SOURCES LH_QtPlugin_LCoreReboot.cpp LH_QtPlugin_LCoreReboot.h
    LIBS psapi user32 shell32 advapi32
    DEFINES LH_LCOREREBOOT_LIBRARY VERSION=1.01)
