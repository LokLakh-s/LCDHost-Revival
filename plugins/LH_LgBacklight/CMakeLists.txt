lh_add_plugin(LH_LgBacklight
    SOURCES
        ../LgCommon/LgUdevSetup.cpp ../LgCommon/LgUdevSetup.h
        LH_LgBacklight.cpp LH_LgBacklight.h LgBacklightDevice.cpp LgBacklightDevice.h
        resources.qrc
    INCLUDES ../LgCommon
    LIBS lh_hid
    DEFINES LGBACKLIGHT_LIBRARY)
