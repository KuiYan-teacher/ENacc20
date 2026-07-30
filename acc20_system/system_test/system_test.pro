# ============================================================
# ACC20 系统集成测试工程文件
# System Integration Test
#
# 模拟完整CAN总线环境，测试所有DPU节点之间的通讯
# 使用Qt Test框架
# ============================================================

# Qt5 核心模块
QT       += core testlib

unix:!macx {
    QT += serialbus
}

CONFIG   += c++17 console
CONFIG   -= app_bundle

TARGET   = SystemTest
TEMPLATE = app

# ============================================================
# 源文件
# ============================================================
SOURCES += \
    main.cpp \
    src/test_runner.cpp \
    src/can_bus_simulator.cpp \
    src/dpu_node_simulator.cpp \
    tests/test_can_protocol.cpp \
    tests/test_bridge_dpu.cpp \
    tests/test_ecr_dpu.cpp \
    tests/test_mei_dpu.cpp \
    tests/test_dgu_dpu.cpp \
    tests/test_esu_dpu.cpp \
    tests/test_control_transfer.cpp

# ============================================================
# 头文件
# ============================================================
HEADERS += \
    src/test_runner.h \
    src/can_bus_simulator.h \
    src/dpu_node_simulator.h \
    tests/test_can_protocol.h \
    tests/test_bridge_dpu.h \
    tests/test_ecr_dpu.h \
    tests/test_mei_dpu.h \
    tests/test_dgu_dpu.h \
    tests/test_esu_dpu.h \
    tests/test_control_transfer.h

# ============================================================
# 包含路径
# ============================================================
INCLUDEPATH += \
    $$PWD \
    $$PWD/src \
    $$PWD/tests \
    $$PWD/../common

ACC20_COMMON_DIR = $$clean_path($$PWD/../common)
include($$ACC20_COMMON_DIR/acc20_common_link.pri)

# ============================================================
# 平台特定配置
# ============================================================
win32 {
    DEFINES += ACC20_NO_CAN_HARDWARE
    DEFINES += ACC20_NO_HARDWARE
}

# ============================================================
# 编译选项
# ============================================================
QMAKE_CXXFLAGS += -Wall -Wextra
