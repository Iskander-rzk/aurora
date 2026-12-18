QT += widgets multimedia network
CONFIG += c++11
TEMPLATE = app
TARGET = MusicPlayer

SOURCES += \
    main.cpp \
    mainwindow.cpp \
    library.cpp \
    controller.cpp

HEADERS += \
    mainwindow.h \
    library.h \
    controller.h

FORMS += mainwindow.ui

win32-g++ {
    QMAKE_CXXFLAGS += -finput-charset=UTF-8 -fexec-charset=UTF-8
}

OBJECTS_DIR = $$OUT_PWD/obj_MusicPlayer
MOC_DIR = $$OUT_PWD/moc_MusicPlayer
UI_DIR = $$OUT_PWD/ui_MusicPlayer
RCC_DIR = $$OUT_PWD/rcc_MusicPlayer
DESTDIR = $$OUT_PWD/bin
