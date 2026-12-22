TARGET = LH_NowPlaying
TEMPLATE = lib
CONFIG  += QAxContainer
QT += network xml
DEFINES += LH_NOWPLAYING_LIBRARY
DEFINES += VERSION=3.03
DEFINES += USEINTERNET


# Windows 10, which Qt 6 and the media sessions (PlayerSystem) need.
DEFINES += WINVER=0x0A00
DEFINES += _WIN32_WINNT=0x0A00

# PlayerSystem reads the Windows media sessions with C++/WinRT (the
# cppwinrt headers of the Windows SDK).
CONFIG += exceptions
LIBS += -lwindowsapp

CONFIG += cf

include(../Plugins.pri)

# TagLib 2 (cover art embedded in audio files): TAGLIB_DIR (qmake or
# environment variable) points to the static build of
# packaging/windows/fetch-deps.ps1.
TAGLIB = $$TAGLIB_DIR
isEmpty(TAGLIB): TAGLIB = $$(TAGLIB_DIR)
!exists($$TAGLIB/include/taglib/fileref.h): \
    error("$$_PRO_FILE_: set TAGLIB_DIR to a TagLib 2 build, see README.md")
DEFINES += TAGLIB TAGLIB_STATIC
INCLUDEPATH += $$quote($$TAGLIB/include/taglib)
LIBS += $$quote(-L$$TAGLIB/lib) -ltag

LIBS += -lwininet -lshell32 -lole32 -loleaut32 -luuid -ladvapi32

INCLUDEPATH += \
    SDKs \
    SDKs/iTunes \
    Players \
    Helpers

LIBS *= -lLH_Image -lLH_Bar -lLH_Text

SOURCES += \
    LH_QtPlugin_NowPlaying.cpp \
    SDKs/iTunes/iTunesCOMInterface_i.c \
    Players/Player.cpp \
    Players/PlayerITunes.cpp \
    Players/PlayerWinamp.cpp \
    Players/PlayerWLM.cpp \
    Players/PlayerFoobar.cpp \
    Players/PlayerVLC.cpp \
    Players/PlayerSpotify.cpp \
    Players/PlayerSystem.cpp \
    Players/SystemMediaSession.cpp \
    Helpers/Internet.cpp \
    Helpers/Cover.cpp \
    Objects/LH_NowPlayingText.cpp \
    Objects/LH_NowPlayingBar.cpp \
    Objects/LH_NowPlayingEmulator.cpp \
    Objects/LH_NowPlayingAlbumArt.cpp \
    Objects/LH_NowPlayingRemoteControl.cpp \
    Objects/LH_NowPlayingImage.cpp

HEADERS += \
    LH_QtPlugin_NowPlaying.h \
    SDKs/iTunes/iTunesCOMInterface.h \
    SDKs/iTunes/DispEx.h \
    Players/Player.h \
    Players/PlayerITunes.h \
    Players/PlayerWinamp.h \
    Players/PlayerWLM.h \
    Players/PlayerFoobar.h \
    Players/PlayerVLC.h \
    Players/PlayerSpotify.h \
    Players/PlayerSystem.h \
    Players/SystemMediaSession.h \
    Helpers/Internet.h \
    Helpers/Cover.h \
    Objects/LH_NowPlayingText.h \
    Objects/LH_NowPlayingBar.h \
    Objects/LH_NowPlayingEmulator.h \
    Objects/LH_NowPlayingAlbumArt.h \
    Objects/LH_NowPlayingRemoteControl.h \
    Objects/LH_NowPlayingImage.h

RESOURCES += \
    LH_NowPlaying.qrc






























