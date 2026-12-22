# The LCDHost application.
add_executable(LCDHost WIN32
    MainWindow.ui AppWelcomeDialog.ui AppDebugDialog.ui AppSourceDialog.ui
    ../lh_logger/LH_Logger.cpp ../lh_logger/LH_Logger.h AppClass.cpp
    AppGraphicsScene.cpp AppGraphicsView.cpp AppInstance.cpp
    AppInstanceTree.cpp AppTreeView.cpp AppSpinBox.cpp LibClass.cpp
    LibInstance.cpp main.cpp MainWindow.cpp AppInstancePreview.cpp
    AppSetupItem.cpp wow64.cpp AppClassTree.cpp AppRawInput.cpp
    RawInputEngine.cpp RawInputDevice.cpp AppListView.cpp
    AppRawInputDialog.cpp AppLibraryThread.cpp AppLibrary.cpp CPUEngine.cpp
    MemoryEngine.cpp NetworkEngine.cpp RemoteWindow.cpp AppAboutDialog.cpp
    LibLibrary.cpp AppWelcomeDialog.cpp AppUpdateCheck.cpp AppDevice.cpp LibDevice.cpp
    AppObject.cpp LibObject.cpp AppSetupFontInfo.cpp AppSetupColorInfo.cpp
    AppSetupFilename.cpp AppSetupInputState.cpp AppSetupInputValue.cpp
    AppScriptEditor.cpp AppId.cpp AppState.cpp AppDebugDialog.cpp
    AppSetupComboBox.cpp AppSetupSpinBox.cpp AppSetupSlider.cpp
    AppSetupProgressBar.cpp AppSetupDoubleSpinBox.cpp AppSetupItemHelp.cpp
    AppOSXInstall.cpp AppSetupListBox.cpp AppSetupButton.cpp
    AppPluginItemDelegate.cpp EventBase.cpp PluginInfo.cpp
    AppSourceDialog.cpp LibSetupItem.cpp AppSourceLinkButton.cpp
    AppTreeWidget.cpp LibDevicePointer.cpp AppSetupItemSubscription.cpp
    AppSetupLink.cpp AppClass.h AppGraphicsScene.h AppGraphicsView.h
    AppInstance.h AppInstanceTree.h AppTreeView.h AppSpinBox.h AppUpdateCheck.h
    EventCreateInstance.h EventDestroyInstance.h LibClass.h LibInstance.h
    MainWindow.h EventRequestRender.h AppInstancePreview.h AppSetupItem.h
    wow64.h LCDHost.h AppClassTree.h AppRawInput.h RawInputEngine.h
    EventRawInput.h RawInputDevice.h EventRawInputRefresh.h AppListView.h
    RawInputLogitech.h AppRawInputDialog.h AppLibraryThread.h AppLibrary.h
    CPUEngine.h EventNotify.h MemoryEngine.h NetworkEngine.h
    EventLayoutChanged.h RemoteWindow.h AppAboutDialog.h LibLibrary.h
    EventLibraryLoaded.h AppWelcomeDialog.h EventClearTimeout.h
    EventClassLoaded.h EventClassRemoved.h EventDeviceChanged.h
    EventCallback.h AppDevice.h LibDevice.h EventCreateAppDevice.h
    EventDestroyAppDevice.h EventRender.h EventDeviceOpen.h
    EventDeviceClose.h EventLogEntry.h AppObject.h EventSetupItem.h
    LibObject.h AppSetupFontInfo.h AppSetupColorInfo.h AppSetupFilename.h
    AppSetupInputState.h AppSetupInputValue.h EventInstanceRendered.h
    EventInstanceRender.h EventSetupItemRefresh.h EventObjectCreated.h
    AppScriptEditor.h AppId.h AppState.h AppDebugDialog.h EventLibraryStop.h
    EventLibraryStart.h EventSetupComplete.h EventDeviceCreate.h
    EventDeviceDestroy.h EventLayoutSaved.h AppSetupComboBox.h
    EventLayoutLoad.h AppSetupSpinBox.h AppSetupSlider.h
    AppSetupProgressBar.h AppSetupDoubleSpinBox.h AppSetupItemHelp.h
    AppSetupListBox.h AppSetupButton.h EventRefreshPlugins.h
    AppPluginItemDelegate.h EventRequestVisibility.h EventBase.h
    EventDebugStateRefresh.h PluginInfo.h EventLoadClassList.h
    EventRequestPolling.h EventRequestUnload.h AppSourceDialog.h
    LibSetupItem.h EventSetupItemEnum.h AppSourceLinkButton.h
    EventObjectDestroy.h AppTreeWidget.h LibDevicePointer.h
    AppSetupItemSubscription.h AppSetupLink.h EventAppStartup.h
    LCDHostResources.qrc
)
if(WIN32)
    target_sources(LCDHost PRIVATE
        CPUEngine_win.cpp MemoryEngine_win.cpp NetworkEngine_win.cpp
        RawInputEngine_win.cpp RawInputDevice_win.cpp CPUEngine_win.h
        MemoryEngine_win.h NetworkEngine_win.h RawInputEngine_win.h
        RawInputDevice_win.h
        lcdhost.rc
    )
    target_link_libraries(LCDHost PRIVATE kernel32 user32 ws2_32 gdi32 hid advapi32 iphlpapi)
elseif(APPLE)
    target_sources(LCDHost PRIVATE
        CPUEngine_mac.cpp MemoryEngine_mac.cpp NetworkEngine_mac.cpp
        RawInputEngine_mac.cpp CPUEngine_mac.h MemoryEngine_mac.h
        NetworkEngine_mac.h RawInputEngine_mac.h
    )
    target_link_libraries(LCDHost PRIVATE "-framework CoreFoundation")
else()
    target_sources(LCDHost PRIVATE
        RawInputEngine_x11.cpp MemoryEngine_x11.cpp NetworkEngine_x11.cpp
        CPUEngine_x11.cpp RawInputEngine_x11.h MemoryEngine_x11.h
        NetworkEngine_x11.h CPUEngine_x11.h
    )
endif()
target_compile_definitions(LCDHost PRIVATE VERSION="${PROJECT_VERSION}")
# The plugin API headers only: LCDHost talks to plugins through lh_plugin.h.
target_include_directories(LCDHost PRIVATE "${PROJECT_SOURCE_DIR}/linkdata/lh_api5plugin")
target_link_libraries(LCDHost PRIVATE lh_hid Qt6::Core Qt6::Gui Qt6::Widgets Qt6::Network)

# Translations of the interface (docs/TRANSLATING.md), compiled into the
# executable under :/i18n, where main.cpp looks for the language of the
# system. The update_translations target refreshes the .ts files from every
# source of the folder, so the texts of the other platforms stay in them.
find_package(Qt6 REQUIRED COMPONENTS LinguistTools)
file(GLOB lcdhost_tr_sources CONFIGURE_DEPENDS
    ${CMAKE_CURRENT_SOURCE_DIR}/*.cpp ${CMAKE_CURRENT_SOURCE_DIR}/*.h
    ${CMAKE_CURRENT_SOURCE_DIR}/*.ui)
qt_add_translations(LCDHost
    TS_FILES translations/lcdhost_de.ts translations/lcdhost_es.ts translations/lcdhost_fr.ts
    SOURCES ${lcdhost_tr_sources}
    RESOURCE_PREFIX /i18n
    NO_GENERATE_PLURALS_TS_FILE
    LUPDATE_OPTIONS -locations none -no-obsolete)
