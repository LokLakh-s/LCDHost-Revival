# The screens are USB serial ports.
find_package(Qt6 REQUIRED COMPONENTS SerialPort)

lh_add_plugin(LH_UsbDisplay
    SOURCES LH_UsbDisplay.cpp LH_UsbDisplay.h TuringScreen.cpp TuringScreen.h
    QT SerialPort
    DEFINES VERSION=1.0.0)
