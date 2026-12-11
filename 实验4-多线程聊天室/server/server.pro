QT += core gui widgets network
CONFIG += c++17
TEMPLATE = app

TARGET = chatserver
DESTDIR = $$PWD/../bin

include($$PWD/../common/common.pri)

SOURCES += \
    main.cpp \
    chatserver.cpp \
    clientsession.cpp \
    serverwindow.cpp

HEADERS += \
    chatserver.h \
    clientsession.h \
    serverwindow.h

RESOURCES += resources.qrc
