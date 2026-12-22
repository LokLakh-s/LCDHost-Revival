lh_add_plugin(LH_Weather CF TRANSLATOR
    SOURCES
        LH_WeatherData.cpp LH_WeatherData.h LH_QtPlugin_Weather.cpp LH_QtPlugin_Weather.h
        LH_WeatherText.cpp LH_WeatherText.h LH_WeatherImage.cpp LH_WeatherImage.h
        LH_WeatherBrowserOpener.cpp LH_WeatherBrowserOpener.h LH_Weather.qrc
    QT Network
    LIBS LH_Text LH_Image
    DEFINES LH_WEATHER_LIBRARY VERSION=2.00)
