lh_add_plugin(LH_NowPlaying CF
    SOURCES
        LH_QtPlugin_NowPlaying.cpp LH_QtPlugin_NowPlaying.h
        Players/Player.cpp Players/Player.h
        Players/PlayerITunes.cpp Players/PlayerITunes.h
        Players/PlayerWinamp.cpp Players/PlayerWinamp.h
        Players/PlayerWLM.cpp Players/PlayerWLM.h
        Players/PlayerFoobar.cpp Players/PlayerFoobar.h
        Players/PlayerVLC.cpp Players/PlayerVLC.h
        Players/PlayerSpotify.cpp Players/PlayerSpotify.h
        Players/PlayerSystem.cpp Players/PlayerSystem.h
        Players/SystemMediaSession.cpp Players/SystemMediaSession.h
        Helpers/Internet.cpp Helpers/Internet.h
        Helpers/Cover.cpp Helpers/Cover.h
        Objects/LH_NowPlayingText.cpp Objects/LH_NowPlayingText.h
        Objects/LH_NowPlayingBar.cpp Objects/LH_NowPlayingBar.h
        Objects/LH_NowPlayingEmulator.cpp Objects/LH_NowPlayingEmulator.h
        Objects/LH_NowPlayingAlbumArt.cpp Objects/LH_NowPlayingAlbumArt.h
        Objects/LH_NowPlayingRemoteControl.cpp Objects/LH_NowPlayingRemoteControl.h
        Objects/LH_NowPlayingImage.cpp Objects/LH_NowPlayingImage.h
        LH_NowPlaying.qrc
    INCLUDES SDKs Players Helpers
    QT Network Xml
    LIBS LH_Image LH_Bar LH_Text
        # PlayerSystem reads the Windows media sessions with C++/WinRT (the
        # cppwinrt headers of the Windows SDK).
        windowsapp
        wininet shell32 ole32 oleaut32 uuid advapi32
    DEFINES LH_NOWPLAYING_LIBRARY VERSION=3.03 USEINTERNET)

# TagLib 2 (cover art embedded in audio files): TAGLIB_DIR (CMake or
# environment variable) points to the static build of
# packaging/windows/fetch-deps.ps1.
lh_dependency_dir(TAGLIB_DIR)
if(NOT EXISTS "${TAGLIB_DIR}/include/taglib/fileref.h")
    message(FATAL_ERROR "Set TAGLIB_DIR to a TagLib 2 build, see README.md")
endif()
target_compile_definitions(LH_NowPlaying PRIVATE TAGLIB TAGLIB_STATIC)
target_include_directories(LH_NowPlaying PRIVATE "${TAGLIB_DIR}/include/taglib")
target_link_libraries(LH_NowPlaying PRIVATE "${TAGLIB_DIR}/lib/tag.lib")
