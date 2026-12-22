# Starts WebKitServer headless and checks what it renders. Build and run with:
#   qmake tests/webkit && make
#   LH_WEBKITSERVER=<path to WebKitServer> ./tst_webkitserver
# (from a build directory, giving the path to this file to qmake).
TEMPLATE = app
TARGET = tst_webkitserver
QT = core gui network testlib
CONFIG += console testcase
CONFIG -= app_bundle

SRC = $$PWD/../..
INCLUDEPATH += $$SRC/plugins/LH_WebKit

SOURCES += \
    tst_webkitserver.cpp \
    $$SRC/plugins/LH_WebKit/WebKitCommand.cpp
HEADERS += $$SRC/plugins/LH_WebKit/WebKitCommand.h
