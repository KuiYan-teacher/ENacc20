# ============================================================
# ACC20 车钟DPU工程文件
# Lever Telegraph Unit (LTU)
# 对标 Kongsberg ACC20 系统手柄车钟单元
#
# 节点ID: NODE_LTU(0x06) 或 NODE_LTU2(0x07)
# 功能: 采集手柄位置、转换为挡位、通过CAN总线发送车钟数据
# ============================================================

QT       += core

# 串口/CAN模块仅在Linux目标平台可用
# Windows平台使用桩实现
unix:!macx {
    QT += serialbus serialport
}

CONFIG   += c++17

TARGET   = DpuLtu
TEMPLATE = app

# ============================================================
# 源文件
# ============================================================
SOURCES += \
    main.cpp \
    src/core/ltu_controller.cpp \
    src/io/lever_encoder.cpp \
    src/config/ltu_config.cpp

# include common implementation sources so DpuBase/CanInterface are linked
SOURCES += \
    ../common/can_protocol.cpp \
    ../common/can_interface.cpp \
    ../common/dpu_base.cpp \
    ../common/app_config.cpp

# ============================================================
# 头文件
# ============================================================
HEADERS += \
    src/core/ltu_controller.h \
    src/io/lever_encoder.h \
    src/config/ltu_config.h

# common headers (for moc and compile)
HEADERS += \
    ../common/can_interface.h \
    ../common/dpu_base.h \
    ../common/app_config.h \
    ../common/can_protocol.h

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

# ============================================================
# 平台特定配置
# ============================================================
unix:!macx {
    # ARM Linux 目标平台
    target.path = /opt/acc20/bin
    INSTALLS += target

    # 配置文件
    config.files = ltu_config.ini
    config.path = /opt/acc20/etc
    INSTALLS += config
}

win32 {
    # Windows 开发/调试平台
    DEFINES += ACC20_DEV_MODE
    DEFINES += ACC20_NO_CAN_HARDWARE
    DEFINES += ACC20_NO_HARDWARE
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
