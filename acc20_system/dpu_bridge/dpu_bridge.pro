# Qt5 核心模块
QT       += core gui widgets

# CAN/串口模块
# 安装: sudo apt install libqt5serialbus5-dev libqt5serialport5-dev
unix:!macx {
    QT += serialbus serialport
}

CONFIG   += c++17

TARGET   = DpuBridge
TEMPLATE = app

# ============================================================
# 源文件
# ============================================================
SOURCES += \
    main.cpp \
    mainwindow.cpp \
    src/core/bridge_controller.cpp \
    src/core/engine_data.cpp \
    src/core/control_position.cpp \
    src/core/alarm_manager.cpp \
    src/config/bridge_config.cpp \
    src/comm/printer_protocol.cpp \
    src/ui/widgets/accgauge.cpp \
    src/ui/widgets/segmentbar.cpp \
    src/ui/widgets/ltulever.cpp \
    src/ui/acp_alarm_page.cpp \
    src/ui/acp_limiter_page.cpp \
    src/ui/acp_control_page.cpp \
    src/ui/acp_misc_page.cpp

# include common implementation sources so DpuBridge links with shared helpers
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
    src/core/bridge_controller.h \
    src/core/engine_data.h \
    src/core/control_position.h \
    src/core/alarm_manager.h \
    src/config/bridge_config.h \
    src/comm/printer_protocol.h \
    src/ui/widgets/accgauge.h \
    src/ui/widgets/segmentbar.h \
    src/ui/widgets/ltulever.h \
    src/ui/acp_alarm_page.h \
    src/ui/acp_limiter_page.h \
    src/ui/acp_control_page.h \
    src/ui/acp_misc_page.h

# include common headers so moc is generated for Q_OBJECT classes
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
    $$PWD/src/comm \
    $$PWD/src/ui/widgets \
    $$PWD/../common \
    $$PWD/../common/src \
    $$PWD/../common/src/core

# ============================================================
# 平台特定配置
# ============================================================
unix:!macx {
    # ARM Linux 目标平台
    target.path = /opt/acc20/bin
    INSTALLS += target

    # 配置文件
    config.files = bridge_config.ini
    config.path = /opt/acc20/etc
    INSTALLS += config
}

win32 {
    # Windows 开发/调试平台
    DEFINES += ACC20_DEV_MODE
    DEFINES += ACC20_NO_CAN_HARDWARE
    DEFINES += ACC20_NO_MODBUS_HARDWARE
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
