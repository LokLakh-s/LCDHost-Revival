# TeamSpeak 5 and 6 (Remote Apps) speak JSON over a WebSocket.
find_package(Qt6 REQUIRED COMPONENTS WebSockets)

lh_add_plugin(LH_TS3 CF
    SOURCES
        LH_QtPlugin_TS3.cpp LH_QtPlugin_TS3.h LH_TS3_ClientList.h LH_TS3_ChannelList.h
        LH_TS3SpeakingImage.cpp LH_TS3MuteImage.cpp LH_TS3MuteImage.h
        LH_TS3ConnectionImage.cpp LH_TS3SpeakingText.cpp LH_TS3NicknameText.cpp
        LH_TS3ChannelNameText.cpp LH_TS3CombinedStatusImage.cpp LH_TS3CombinedStatusImage.h
        LH_TS3_RemoteApps.cpp LH_TS3_RemoteApps.h
        LH_TS3.qrc
    QT Network WebSockets
    LIBS LH_Image LH_Text
    DEFINES LH_TS3_LIBRARY VERSION=1.2.0)
