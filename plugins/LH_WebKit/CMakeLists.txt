# The plugin, and WebKitServer, the program that renders the pages for it
# with Qt WebEngine.
lh_add_plugin(LH_WebKit CF
    SOURCES
        WebKitCommand.cpp WebKitCommand.h
        WebKit_Plugin/LH_QtPlugin_WebKit.cpp WebKit_Plugin/LH_QtPlugin_WebKit.h
        WebKit_Plugin/LH_WebKit.cpp WebKit_Plugin/LH_WebKit.h
        WebKit_Plugin/LH_WebKitHTML.cpp WebKit_Plugin/LH_WebKitHTML.h
        WebKit_Plugin/LH_WebKitURL.cpp WebKit_Plugin/LH_WebKitURL.h
        WebKit_Plugin/LH_WebKitFile.cpp WebKit_Plugin/LH_WebKitFile.h
        WebKit_Plugin/LH_RSSText.cpp WebKit_Plugin/LH_RSSText.h
        WebKit_Plugin/LH_RSSFeed.cpp WebKit_Plugin/LH_RSSFeed.h
        WebKit_Plugin/LH_RSSParser.cpp WebKit_Plugin/LH_RSSParser.h
        WebKit_Plugin/LH_RSSInterface.cpp WebKit_Plugin/LH_RSSInterface.h
        WebKit_Plugin/LH_RSSBody.cpp WebKit_Plugin/LH_RSSBody.h
    INCLUDES WebKit_Plugin
    QT Network Xml
    LIBS LH_Text
    DEFINES LH_WEBKIT_LIBRARY)

find_package(Qt6 REQUIRED COMPONENTS WebEngineWidgets)
add_executable(WebKitServer WIN32
    WebKitCommand.cpp WebKitCommand.h
    WebKit_Server/WebKitServerMain.cpp
    WebKit_Server/WebKitRequest.cpp WebKit_Server/WebKitRequest.h
    WebKit_Server/WebKitServerWindow.cpp WebKit_Server/WebKitServerWindow.h
    WebKit_Server/WebKitServerWindow.ui
    WebKit_Server/EventWebKitHeartbeat.h
)
target_include_directories(WebKitServer PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}" "${CMAKE_CURRENT_SOURCE_DIR}/WebKit_Server"
    "${PROJECT_SOURCE_DIR}/plugins" "${PROJECT_SOURCE_DIR}/linkdata/lh_api5plugin")
target_link_libraries(WebKitServer PRIVATE lh_api5plugin Qt6::Network Qt6::WebEngineWidgets)
