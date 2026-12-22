lh_add_plugin(LH_Lg160x43
    SOURCES
        ../LgCommon/LgUdevSetup.cpp ../LgCommon/LgUdevSetup.h
        LH_Lg160x43.cpp LH_Lg160x43.h Lg160x43Device.cpp Lg160x43Device.h
        Lg160x43Model.cpp Lg160x43Model.h
    INCLUDES ../LgCommon
    LIBS lh_hid
    DEFINES LG160X43_LIBRARY)
