# Unit tests of the HWiNFO shared memory reader of the Monitoring plugin
# (the plugin itself is Windows only). Build and run them with:
#   qmake tests/hwinfo && make && ./tst_hwinfo
# (from a build directory, giving the path to this file to qmake).
TEMPLATE = app
TARGET = tst_hwinfo
QT = core testlib
CONFIG += console testcase
CONFIG -= app_bundle

SRC = $$PWD/../..
INCLUDEPATH += $$SRC/plugins/LH_Monitoring/Sources

SOURCES += \
    tst_hwinfo.cpp \
    $$SRC/plugins/LH_Monitoring/Sources/LH_HWiNFOReader.cpp
HEADERS += $$SRC/plugins/LH_Monitoring/Sources/LH_HWiNFOReader.h
