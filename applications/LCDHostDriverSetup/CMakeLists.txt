# Windows only: installs the WinUSB driver of the G19 display interface.
# LIBWDI_DIR points to a libwdi source tree built with its Visual Studio
# solution for x64, Release (see README.md).
add_executable(LCDHostDriverSetup main.c LCDHostDriverSetup.manifest)
set_target_properties(LCDHostDriverSetup PROPERTIES
    AUTOMOC OFF AUTOUIC OFF AUTORCC OFF
    # libwdi.lib is built against the static C runtime.
    MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
target_include_directories(LCDHostDriverSetup PRIVATE "${LIBWDI_DIR}/libwdi")
target_link_libraries(LCDHostDriverSetup PRIVATE
    "${LIBWDI_DIR}/x64/Release/lib/libwdi.lib"
    setupapi newdev ntdll crypt32 advapi32 shell32 ole32 user32 gdi32)
# The manifest asks for administrator rights; the linker adds none of its own.
target_link_options(LCDHostDriverSetup PRIVATE /MANIFESTUAC:NO)
