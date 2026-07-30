QT       += core

unix:!macx {
    QT += serialbus serialport
}

CONFIG   += c++17 console
CONFIG   -= app_bundle
TARGET   = DpuDgu
TEMPLATE = app

SOURCES += \
    main.cpp \
    src/core/dgu_controller.cpp \
    src/core/pid_controller.cpp \
    src/io/fuel_actuator.cpp \
    src/config/dgu_config.cpp

HEADERS += \
    src/core/dgu_controller.h \
    src/core/pid_controller.h \
    src/io/fuel_actuator.h \
    src/config/dgu_config.h

INCLUDEPATH += \
    $$PWD \
    $$PWD/src \
    $$PWD/src/core \
    $$PWD/src/config \
    $$PWD/src/io \
    $$PWD/../common

ACC20_COMMON_DIR = $$clean_path($$PWD/../common)
include($$ACC20_COMMON_DIR/acc20_common_link.pri)

win32 {
    DEFINES += ACC20_DEV_MODE ACC20_NO_CAN_HARDWARE ACC20_NO_HARDWARE
}

unix:!macx {
    target.path = /opt/acc20/dgu/bin
    INSTALLS += target
}
