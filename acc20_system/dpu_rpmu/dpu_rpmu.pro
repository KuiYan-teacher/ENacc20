# ============================================================
# ACC20 转速检测DPU (RPMU) 工程文件
# 采集主机实际转速(来自磁电式/光电式转速传感器)
# 节点ID: NODE_RPMU1 (0x02) 或 NODE_RPMU2 (0x03) (通过配置选择)
# 双冗余设计(RPMU1和RPMU2)
# 纯后台进程，无GUI
# ============================================================

QT       += core

unix:!macx {
    QT += serialbus
}

CONFIG   += c++17 console
CONFIG   -= app_bundle

TARGET   = DpuRpmu
TEMPLATE = app

# ============================================================
# 源文件
# ============================================================
SOURCES += \
    main.cpp \
    src/core/rpmu_controller.cpp \
    src/core/rpm_calculator.cpp \
    src/io/rpm_sensor.cpp \
    src/config/rpmu_config.cpp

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

# ============================================================
# 头文件
# ============================================================
HEADERS += \
    src/core/rpmu_controller.h \
    src/core/rpm_calculator.h \
    src/io/rpm_sensor.h \
    src/config/rpmu_config.h

# ============================================================
# 包含路径
# ============================================================
INCLUDEPATH += \
    $$PWD \
    $$PWD/src \
    $$PWD/src/core \
    $$PWD/src/io \
    $$PWD/src/config \
    $$PWD/../../common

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
    target.path = /opt/acc20/rpmu/bin
    INSTALLS += target

    # 配置文件
    config.files = rpmu_config.ini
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
