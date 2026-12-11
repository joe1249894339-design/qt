QT += core gui widgets network
CONFIG += c++17
TEMPLATE = app

TARGET = chatclient
DESTDIR = $$PWD/../bin

include($$PWD/../common/common.pri)

SOURCES += \
    main.cpp \
    chatclient.cpp \
    clientwindow.cpp

HEADERS += \
    chatclient.h \
    clientwindow.h

RESOURCES += resources.qrc
