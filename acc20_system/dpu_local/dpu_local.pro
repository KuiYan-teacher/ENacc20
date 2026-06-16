QT       += core gui widgets

unix:!macx {
    QT += serialbus serialport
}

CONFIG   += c++17

TARGET   = DpuLocal
TEMPLATE = app

# ============================================================
# 源文件
# ============================================================
SOURCES += \
    main.cpp \
    mainwindow.cpp \
    src/core/local_controller.cpp \
    src/core/engine_data.cpp \
    src/config/local_config.cpp \
    src/ui/local_main_page.cpp \
    src/ui/local_control_page.cpp

SOURCES += \
    ../common/can_protocol.cpp \
    ../common/can_interface.cpp \
    ../common/dpu_base.cpp \
    ../common/app_config.cpp

# ============================================================
# 头文件
# ============================================================
HEADERS += \
    mainwindow.h \
    src/core/local_controller.h \
    src/core/engine_data.h \
    src/config/local_config.h \
    src/ui/local_main_page.h \
    src/ui/local_control_page.h

HEADERS += \
    ../common/can_interface.h \
    ../common/dpu_base.h \
    ../common/app_config.h \
    ../common/can_protocol.h \
    ../common/canbus_stub.h

# ============================================================
# 包含路径
# ============================================================
INCLUDEPATH += \
    $$PWD \
    $$PWD/src \
    $$PWD/src/core \
    $$PWD/src/config \
    $$PWD/src/ui \
    $$PWD/../common \
    $$PWD/../common/src \
    $$PWD/../common/src/core

# ============================================================
# 平台特定配置
# ============================================================
unix:!macx {
    target.path = /opt/acc20/bin
    INSTALLS += target

    config.files = local_config.ini
    config.path = /opt/acc20/etc
    INSTALLS += config
}

win32 {
    DEFINES += ACC20_DEV_MODE
    DEFINES += ACC20_NO_CAN_HARDWARE
}

# ============================================================
# 编译选项
# ============================================================
QMAKE_CXXFLAGS += -Wall -Wextra

CONFIG(release, debug|release) {
    QMAKE_CXXFLAGS += -O2
    DEFINES += QT_NO_DEBUG_OUTPUT
}

CONFIG(debug, debug|release) {
    QMAKE_CXXFLAGS += -O0 -g
    DEFINES += ACC20_DEBUG
}
