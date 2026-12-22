# Shared settings and helpers of the LCDHost build.

# Everything LCDHost runs goes to LCDHost.app/bin, the layout the packaging
# scripts, the tests and the plugin loader expect. The generator expression
# keeps multi-config generators from adding a Release/ or Debug/ folder.
set(LH_BIN_DIR "${PROJECT_BINARY_DIR}/LCDHost.app/bin")
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY "${LH_BIN_DIR}$<0:>")
set(CMAKE_LIBRARY_OUTPUT_DIRECTORY "${LH_BIN_DIR}$<0:>")
set(CMAKE_ARCHIVE_OUTPUT_DIRECTORY "${PROJECT_BINARY_DIR}/lib$<0:>")

# Libraries and plugins find each other next to the executable. On macOS,
# packaging/macos/build-app.sh moves them into a real bundle: the libraries
# to Contents/Frameworks, the plugins to Contents/PlugIns.
if(APPLE)
    set(CMAKE_BUILD_RPATH "@loader_path;@loader_path/../Frameworks")
    set(CMAKE_INSTALL_RPATH "@loader_path;@loader_path/../Frameworks")
else()
    set(CMAKE_BUILD_RPATH_USE_ORIGIN ON)
    set(CMAKE_BUILD_RPATH "$ORIGIN")
    set(CMAKE_INSTALL_RPATH "$ORIGIN")
endif()

add_compile_definitions(CHANGESET="unknown" REVISION=0)
if(WIN32)
    # Windows 10 or later, as Qt 6 requires.
    add_compile_definitions(WINVER=0x0A00 _WIN32_WINNT=0x0A00)
    # The Win32 API in its wide character form.
    add_compile_definitions(UNICODE _UNICODE)
    if(MSVC)
        add_compile_definitions(_CRT_SECURE_NO_WARNINGS _ENABLE_EXTENDED_ALIGNED_STORAGE)
        # The sources are UTF-8, whatever the code page of the machine.
        add_compile_options(/utf-8)
    endif()
    # Win32 API used directly by several plugins (window lookup, messages).
    link_libraries(user32)
endif()

# The CI builds with LH_WARNINGS_AS_ERRORS=ON: the build stays free of
# compiler warnings.
option(LH_WARNINGS_AS_ERRORS "Treat compiler warnings as errors" OFF)
if(MSVC)
    add_compile_options(/W3 $<$<BOOL:${LH_WARNINGS_AS_ERRORS}>:/WX>)
else()
    add_compile_options(-Wall -Wextra $<$<BOOL:${LH_WARNINGS_AS_ERRORS}>:-Werror>)
endif()

# A directory given as a CMake variable or, failing that, as an environment
# variable (as packaging/windows/fetch-deps.ps1 sets them).
function(lh_dependency_dir var)
    if(NOT ${var} AND DEFINED ENV{${var}})
        set(${var} "$ENV{${var}}" PARENT_SCOPE)
    endif()
endfunction()

# Copies a DLL next to the executables once, at configure time.
function(lh_copy_dll file)
    file(COPY "${file}" DESTINATION "${LH_BIN_DIR}")
endfunction()

# lh_add_library(<target> <sources>...)
# A shared library in LCDHost.app/bin. VERSION and SOVERSION keep the file
# names of earlier releases (libLH_Text.so.1.0.0 on Linux): LCDHost stores
# the settings of a plugin under the name of its file. macOS had no release
# to stay compatible with: there the file is plainly libLH_Text.dylib.
function(lh_add_library target)
    add_library(${target} SHARED ${ARGN})
    if(NOT APPLE)
        set_target_properties(${target} PROPERTIES VERSION 1.0.0 SOVERSION 1)
    endif()
    target_link_libraries(${target} PRIVATE Qt6::Core Qt6::Gui Qt6::Widgets)
endfunction()

# lh_add_plugin(<target>
#               SOURCES <files>...
#               [CF] [DATACOLLECTION] [TRANSLATOR]
#               [QT <modules>...] [LIBS <targets or libraries>...]
#               [DEFINES <definitions>...] [INCLUDES <directories>...])
# A plugin: a shared library that uses the plugin API. CF, DATACOLLECTION
# and TRANSLATOR add the codeleap helpers (conditional formatting, data
# lines, translation of fixed texts).
function(lh_add_plugin target)
    cmake_parse_arguments(PARSE_ARGV 1 ARG "CF;DATACOLLECTION;TRANSLATOR" ""
        "SOURCES;QT;LIBS;DEFINES;INCLUDES")
    lh_add_library(${target} ${ARG_SOURCES})
    target_include_directories(${target} PRIVATE
        "${CMAKE_CURRENT_SOURCE_DIR}" "${PROJECT_SOURCE_DIR}/plugins" ${ARG_INCLUDES})
    target_link_libraries(${target} PRIVATE lh_api5plugin)
    if(ARG_CF)
        target_link_libraries(${target} PRIVATE lh_cf)
    endif()
    if(ARG_DATACOLLECTION)
        target_link_libraries(${target} PRIVATE lh_datacollection)
    endif()
    if(ARG_TRANSLATOR)
        target_link_libraries(${target} PRIVATE lh_simpletranslator)
    endif()
    foreach(module IN LISTS ARG_QT)
        target_link_libraries(${target} PRIVATE Qt6::${module})
    endforeach()
    target_link_libraries(${target} PRIVATE ${ARG_LIBS})
    target_compile_definitions(${target} PRIVATE ${ARG_DEFINES})
endfunction()
