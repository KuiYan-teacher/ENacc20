# ============================================================
# ACC20 主机安全单元 DPU (ESU) 工程文件
# 独立的安全保护单元，实现自动降速(Slow Down)和自动停车(Shut Down)
# 节点ID: NODE_ESU (0x01)
# 纯后台进程，无GUI
# ============================================================

QT       += core

unix:!macx {
    QT += serialbus
}

CONFIG   += c++17 console
CONFIG   -= app_bundle

TARGET   = DpuEsu
TEMPLATE = app

# ============================================================
# 源文件
# ============================================================
SOURCES += \
    main.cpp \
    src/core/esu_controller.cpp \
    src/core/safety_logic.cpp \
    src/io/safety_sensor.cpp \
    src/config/esu_config.cpp

unix:!macx {
    SOURCES += ../../common/can_interface.cpp
}

# ============================================================
# 头文件
# ============================================================
HEADERS += \
    src/core/esu_controller.h \
    src/core/safety_logic.h \
    src/io/safety_sensor.h \
    src/config/esu_config.h

# ============================================================
# 包含路径
# ============================================================
INCLUDEPATH += \
    $$PWD \
    $$PWD/src \
    $$PWD/src/core \
    $$PWD/src/io \
    $$PWD/src/config \
    $$PWD/../common

# include common implementation sources so DpuBase/CanInterface are linked
SOURCES += \
    ../common/can_protocol.cpp \
    ../common/dpu_base.cpp \
    ../common/app_config.cpp

# common headers for moc/compile
HEADERS += \
    ../common/can_interface.h \
    ../common/dpu_base.h \
    ../common/app_config.h \
    ../common/can_protocol.h

# ============================================================
# 平台特定配置
# ============================================================
win32 {
    # Windows 开发/调试平台
    DEFINES += ACC20_DEV_MODE
    DEFINES += ACC20_NO_CAN_HARDWARE
    DEFINES += ACC20_NO_HARDWARE
}

unix:!macx {
    # ARM Linux 目标平台
    target.path = /opt/acc20/esu/bin
    INSTALLS += target

    # 配置文件
    config.files = esu_config.ini
    config.path = /opt/acc20/etc
    INSTALLS += config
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
