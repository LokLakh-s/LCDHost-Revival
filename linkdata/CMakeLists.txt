# The plugin API: lh_plugin.h (C) and the Qt classes plugins derive from.
lh_add_library(lh_api5plugin
    lh_api5plugin/lh_plugin.h
    lh_api5plugin/lh_systemstate.h
    lh_api5plugin/LH_QtCPU.cpp lh_api5plugin/LH_QtCPU.h
    lh_api5plugin/LH_QtDevice.cpp lh_api5plugin/LH_QtDevice.h
    lh_api5plugin/LH_QtInstance.cpp lh_api5plugin/LH_QtInstance.h
    lh_api5plugin/LH_QtNetwork.cpp lh_api5plugin/LH_QtNetwork.h
    lh_api5plugin/LH_QtObject.cpp lh_api5plugin/LH_QtObject.h
    lh_api5plugin/LH_QtPlugin.cpp lh_api5plugin/LH_QtPlugin.h
    lh_api5plugin/LH_QtSetupItem.cpp lh_api5plugin/LH_QtSetupItem.h
    lh_api5plugin/LH_Qt_QString.cpp lh_api5plugin/LH_Qt_QString.h
    lh_api5plugin/LH_Qt_InputState.h
    lh_api5plugin/LH_Qt_InputValue.h
    lh_api5plugin/LH_Qt_QColor.h
    lh_api5plugin/LH_Qt_QFileInfo.h
    lh_api5plugin/LH_Qt_QFont.h
    lh_api5plugin/LH_Qt_QImage.h
    lh_api5plugin/LH_Qt_QProgressBar.h
    lh_api5plugin/LH_Qt_QSlider.h
    lh_api5plugin/LH_Qt_QStringList.h
    lh_api5plugin/LH_Qt_QTextEdit.h
    lh_api5plugin/LH_Qt_bool.h
    lh_api5plugin/LH_Qt_float.h
    lh_api5plugin/LH_Qt_int.h
)
target_compile_definitions(lh_api5plugin PRIVATE LH_API5PLUGIN_LIBRARY)
target_include_directories(lh_api5plugin PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/lh_api5plugin")
# The classes of the API use Qt in their headers.
target_link_libraries(lh_api5plugin PUBLIC Qt6::Core Qt6::Gui Qt6::Widgets)
