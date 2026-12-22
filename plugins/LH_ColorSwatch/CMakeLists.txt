lh_add_plugin(LH_ColorSwatch CF
    SOURCES
        LH_QtPlugin_ColorSwatch.cpp LH_QtPlugin_ColorSwatch.h LH_ColorSwatch.cpp LH_ColorSwatch.h
        LH_ColorSwatchCPUAverage.cpp LH_ColorSwatchMemPhysical.cpp LH_ColorSwatchMemVirtual.cpp
        LH_ColorSwatchNetIn.cpp LH_ColorSwatchNetOut.cpp
    LIBS LH_Decor
    DEFINES LH_COLORSWATCH_LIBRARY VERSION=1.00)
