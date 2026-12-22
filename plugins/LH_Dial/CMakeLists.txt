lh_add_plugin(LH_Dial
    SOURCES
        LH_QtPlugin_Dial.cpp LH_QtPlugin_Dial.h LH_Dial.cpp LH_Dial.h
        LH_DialCPUAverage.cpp LH_DialCPUHistogram.cpp LH_DialNetOut.cpp LH_DialNetIn.cpp
        LH_DialMemVirtual.cpp LH_DialMemPhysical.cpp LH_DialTime.cpp LH_DialTime.h
        LH_DialTest.cpp LH_PieCPUAverage.cpp LH_PieCPUHistogram.cpp LH_PieMem.cpp
    DEFINES LH_DIAL_LIBRARY VERSION=1.05)
