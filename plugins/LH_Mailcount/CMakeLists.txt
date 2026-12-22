lh_add_plugin(LH_Mailcount CF
    SOURCES
        LH_Mailcount.cpp LH_Mailcount.h LH_QtPlugin_Mailcount.cpp LH_QtPlugin_Mailcount.h
        LH_MailcountText.cpp LH_MailcountText.h LH_Mailcount.qrc
    LIBS LH_Text
    DEFINES LH_MAILCOUNT_LIBRARY)
