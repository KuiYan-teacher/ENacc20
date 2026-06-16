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
    $$PWD/src/config \
    $$PWD/src/io \
    $$PWD/../common

# include common implementation sources so DpuBase/CanInterface are linked
SOURCES += \
    ../common/can_protocol.cpp \
    ../common/can_interface.cpp \
    ../common/dpu_base.cpp \
    ../common/app_config.cpp

# common headers for moc and compile
HEADERS += \
    ../common/can_interface.h \
    ../common/dpu_base.h \
    ../common/app_config.h \
    ../common/can_protocol.h

win32 {
    DEFINES += ACC20_DEV_MODE ACC20_NO_HARDWARE
}

unix:!macx {
    target.path = /opt/acc20/dgu/bin
    INSTALLS += target
}
