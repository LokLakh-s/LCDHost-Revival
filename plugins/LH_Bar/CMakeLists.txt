lh_add_plugin(LH_Bar CF
    SOURCES
        LH_QtPlugin_Bar.cpp LH_QtPlugin_Bar.h LH_Bar.cpp LH_Bar.h
        LH_BarNetIn.cpp LH_BarNetOut.cpp LH_BarMemPhysical.cpp LH_BarMemVirtual.cpp
        LH_BarCPUAverage.cpp LH_BarCPUHistogram.cpp
    DEFINES LH_BAR_LIBRARY)
