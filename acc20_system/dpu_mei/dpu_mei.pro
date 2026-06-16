QT       += core

unix:!macx {
    QT += serialbus serialport
}

CONFIG   += c++17 console
CONFIG   -= app_bundle
TARGET   = DpuMei
TEMPLATE = app

SOURCES += \
    main.cpp \
    src/core/mei_controller.cpp \
    src/core/engine_logic.cpp \
    src/io/sensor_interface.cpp \
    src/io/actuator_interface.cpp \
    src/config/mei_config.cpp

HEADERS += \
    src/core/mei_controller.h \
    src/core/engine_logic.h \
    src/io/sensor_interface.h \
    src/io/actuator_interface.h \
    src/config/mei_config.h

INCLUDEPATH += \
    $$PWD \
    $$PWD/src \
    $$PWD/../common

SOURCES += \
    ../common/can_protocol.cpp \
    ../common/can_interface.cpp \
    ../common/dpu_base.cpp \
    ../common/app_config.cpp

HEADERS += \
    ../common/can_interface.h \
    ../common/dpu_base.h \
    ../common/app_config.h \
    ../common/can_protocol.h

win32 {
    DEFINES += ACC20_DEV_MODE ACC20_NO_HARDWARE
}

unix:!macx {
    target.path = /opt/acc20/mei/bin
    INSTALLS += target
}
