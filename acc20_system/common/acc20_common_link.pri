# 根影子工程中链接 acc20_common；单节点独立 qmake 时直接编译公共源码。

isEmpty(ACC20_COMMON_DIR) {
    error("ACC20_COMMON_DIR must be set before including acc20_common_link.pri")
}

ACC20_COMMON_LIB_DIR = $$clean_path($$OUT_PWD/../common)
ACC20_COMMON_LIB_FILE = $$ACC20_COMMON_LIB_DIR/libacc20_common.a
win32-msvc:ACC20_COMMON_LIB_FILE = $$ACC20_COMMON_LIB_DIR/acc20_common.lib

exists($$ACC20_COMMON_LIB_FILE) {
    LIBS += -L$$ACC20_COMMON_LIB_DIR -lacc20_common
} else {
    message("acc20_common library not found; using standalone source fallback")
    include($$ACC20_COMMON_DIR/acc20_common_sources.pri)

    win32 {
        DEFINES += ACC20_DEV_MODE ACC20_NO_CAN_HARDWARE
    }
}

