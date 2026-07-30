QT += core

unix:!macx {
    QT += serialbus
}

CONFIG += c++17 staticlib
CONFIG -= app_bundle

TEMPLATE = lib
TARGET = acc20_common

ACC20_COMMON_DIR = $$PWD
include($$PWD/acc20_common_sources.pri)

win32 {
    DEFINES += ACC20_DEV_MODE ACC20_NO_CAN_HARDWARE
}

QMAKE_CXXFLAGS += -Wall -Wextra
