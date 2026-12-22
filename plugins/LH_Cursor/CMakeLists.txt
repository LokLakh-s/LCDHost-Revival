lh_add_plugin(LH_Cursor CF
    SOURCES
        actionType.cpp actionType.h LH_QtPlugin_Cursor.cpp LH_QtPlugin_Cursor.h
        LH_CursorData.cpp LH_CursorData.h LH_CursorController.cpp LH_CursorController.h
        LH_CursorRectangle.cpp LH_CursorRectangle.h LH_CursorPage.cpp LH_CursorPage.h
        LH_CursorImage.cpp LH_CursorImage.h LH_QuickAction.cpp LH_QuickAction.h
        LH_CursorReceiver.cpp LH_CursorReceiver.h LH_CursorAction.cpp LH_CursorAction.h
    QT Network Xml
    LIBS LH_Decor LH_Image
    DEFINES LH_CURSOR_LIBRARY VERSION=2.10)
