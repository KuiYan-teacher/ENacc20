# ACC20 公共模块源码清单。
# 静态库工程和单节点回退构建共用此文件，避免两套清单漂移。

isEmpty(ACC20_COMMON_DIR) {
    ACC20_COMMON_DIR = $$PWD
}

SOURCES += \
    $$ACC20_COMMON_DIR/app_config.cpp \
    $$ACC20_COMMON_DIR/can_interface.cpp \
    $$ACC20_COMMON_DIR/can_protocol.cpp \
    $$ACC20_COMMON_DIR/config_path.cpp \
    $$ACC20_COMMON_DIR/control_authority.cpp \
    $$ACC20_COMMON_DIR/dpu_base.cpp

HEADERS += \
    $$ACC20_COMMON_DIR/app_config.h \
    $$ACC20_COMMON_DIR/can_interface.h \
    $$ACC20_COMMON_DIR/can_protocol.h \
    $$ACC20_COMMON_DIR/canbus_stub.h \
    $$ACC20_COMMON_DIR/config_path.h \
    $$ACC20_COMMON_DIR/control_authority.h \
    $$ACC20_COMMON_DIR/dpu_base.h \
    $$ACC20_COMMON_DIR/src/core/enums.h

INCLUDEPATH += \
    $$ACC20_COMMON_DIR \
    $$ACC20_COMMON_DIR/src \
    $$ACC20_COMMON_DIR/src/core

