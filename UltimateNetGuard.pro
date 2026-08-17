QT += core gui widgets network

greaterThan(QT_MAJOR_VERSION, 4): QT += widgets

CONFIG += c++14
TARGET = UltimateNetGuard
TEMPLATE = app

SOURCES += \
    src/main.cpp \
    src/core/mainwindow.cpp \
    src/network/networkmonitor.cpp \
    src/network/packetparser.cpp \
    src/firewall/firewallmanager.cpp \
    src/hardware/hardwaremonitor.cpp \
    src/taskbar/taskbaroverlay.cpp

HEADERS += \
    src/core/mainwindow.h \
    src/core/version.h \
    src/network/networkmonitor.h \
    src/network/packetparser.h \
    src/firewall/firewallmanager.h \
    src/hardware/hardwaremonitor.h \
    src/taskbar/taskbaroverlay.h

FORMS += \
    src/ui/mainwindow.ui

win32 {
    LIBS += -lws2_32 -liphlpapi -lole32 -loleaut32 -luuid \
            -lwbemidl -lpdh -ladvapi32 -lshell32 -ldxgi
    RC_FILE = appicon.rc
}

DESTDIR = $$PWD/release
