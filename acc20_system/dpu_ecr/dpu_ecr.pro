# Qt5 核心模块
QT       += core gui widgets

# CAN/串口模块
# 安装: sudo apt install libqt5serialbus5-dev libqt5serialport5-dev
unix:!macx {
    QT += serialbus serialport
}

CONFIG   += c++17

TARGET   = DpuEcr
TEMPLATE = app

# ============================================================
# 源文件
# ============================================================
SOURCES += \
    main.cpp \
    mainwindow.cpp \
    src/core/ecr_controller.cpp \
    src/core/engine_data.cpp \
    src/core/control_position.cpp \
    src/config/ecr_config.cpp \
    src/ui/ecr_main_page.cpp \
    src/ui/ecr_alarm_page.cpp \
    src/ui/ecr_engine_page.cpp

# include common implementation sources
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
    src/core/ecr_controller.h \
    src/core/engine_data.h \
    src/core/control_position.h \
    src/config/ecr_config.h \
    src/ui/ecr_main_page.h \
    src/ui/ecr_alarm_page.h \

# include common headers for moc generation
HEADERS += \
    ../common/can_interface.h \
    ../common/dpu_base.h \
    ../common/app_config.h \
    ../common/can_protocol.h \
    ../common/canbus_stub.h \
    src/ui/ecr_engine_page.h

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
win32 {
    # Windows 开发/调试平台
    DEFINES += ACC20_DEV_MODE
    DEFINES += ACC20_NO_CAN_HARDWARE
}

# ============================================================
# 编译选项
# ============================================================
QMAKE_CXXFLAGS += -Wall -Wextra

# 发布版本优化
CONFIG(release, debug|release) {
    QMAKE_CXXFLAGS += -O2
    DEFINES += QT_NO_DEBUG_OUTPUT
}

# 调试版本
CONFIG(debug, debug|release) {
    QMAKE_CXXFLAGS += -O0 -g
    DEFINES += ACC20_DEBUG
}
