QT       += core gui widgets sql

CONFIG   += c++17
TEMPLATE  = app
TARGET    = ClinicSystem

# 源文件按 UTF-8 处理，保证中文字面量正确
QMAKE_CXXFLAGS += -finput-charset=UTF-8 -fexec-charset=UTF-8

INCLUDEPATH += .

HEADERS += \
    appinfo.h \
    database.h \
    logindialog.h \
    registerdialog.h \
    mainwindow.h \
    welcomepage.h \
    patientpage.h \
    patientdialog.h \
    delegates.h

SOURCES += \
    main.cpp \
    database.cpp \
    logindialog.cpp \
    registerdialog.cpp \
    mainwindow.cpp \
    welcomepage.cpp \
    patientpage.cpp \
    patientdialog.cpp \
    delegates.cpp

RESOURCES += resources.qrc
