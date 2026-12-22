lh_add_plugin(LH_Text CF
    SOURCES
        LH_QtPlugin_Text.cpp LH_QtPlugin_Text.h LH_Text.cpp LH_Text.h
        LH_TextTime.cpp LH_TextDate.cpp LH_TextCPULoad.cpp
        LH_TextFile.cpp LH_TextFile.h LH_TextNumber.cpp LH_TextNumber.h
        LH_TextNetInbound.cpp LH_TextNetOutbound.cpp
        LH_TextMemPhysicalFree.cpp LH_TextMemPhysicalTotal.cpp LH_TextMemPhysicalUsed.cpp
        LH_TextMemVirtualFree.cpp LH_TextMemVirtualTotal.cpp LH_TextMemVirtualUsed.cpp
        LH_TextStatic.cpp LH_TextNetInTotal.cpp LH_TextNetOutTotal.cpp
    DEFINES LH_TEXT_LIBRARY)
