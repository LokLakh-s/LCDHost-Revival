lh_add_plugin(LH_DataViewer CF
    SOURCES
        LH_QtPlugin_DataViewer.cpp LH_QtPlugin_DataViewer.h
        LH_DataViewerConnector.cpp LH_DataViewerConnector.h
        LH_DataViewerText.cpp LH_DataViewerText.h
        LH_DataViewerImage.cpp LH_DataViewerImage.h
        LH_DataViewerBar.cpp LH_DataViewerBar.h
        LH_DataViewerExpiredImage.cpp LH_DataViewerExpiredImage.h
        LH_DataViewerData.cpp LH_DataViewerData.h
        LH_DataViewerDial.cpp LH_DataViewerDial.h
        LH_DataViewerDataTypes.cpp LH_DataViewerDataTypes.h
        LH_DataViewerAddress.h
    QT Network Xml
    LIBS LH_Text LH_Bar LH_Dial $<$<PLATFORM_ID:Windows>:version>
    DEFINES LH_DATAVIEWER_LIBRARY VERSION=1.05)
