# Unit tests of the memory addresses of the DataViewer plugin. Build and run
# them with:
#   qmake tests/dataviewer && make && ./tst_dataviewer
# (from a build directory, giving the path to this file to qmake).
TEMPLATE = app
TARGET = tst_dataviewer
QT = core testlib
CONFIG += console testcase
CONFIG -= app_bundle

SRC = $$PWD/../..
INCLUDEPATH += $$SRC/plugins/LH_DataViewer

SOURCES += tst_dataviewer.cpp
HEADERS += $$SRC/plugins/LH_DataViewer/LH_DataViewerAddress.h
