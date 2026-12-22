# Unit tests of the RSS and Atom feed parser of the WebKit plugin. Build and
# run them with:
#   qmake tests/rss && make && ./tst_rss
# (from a build directory, giving the path to this file to qmake).
TEMPLATE = app
TARGET = tst_rss
QT = core testlib
CONFIG += console testcase
CONFIG -= app_bundle

SRC = $$PWD/../..
INCLUDEPATH += $$SRC/plugins/LH_WebKit/WebKit_Plugin

SOURCES += \
    tst_rss.cpp \
    $$SRC/plugins/LH_WebKit/WebKit_Plugin/LH_RSSParser.cpp
HEADERS += $$SRC/plugins/LH_WebKit/WebKit_Plugin/LH_RSSParser.h
