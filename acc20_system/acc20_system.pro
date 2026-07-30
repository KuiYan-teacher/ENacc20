TEMPLATE = subdirs
CONFIG += ordered

SUBDIRS += \
    common \
    dpu_esu \
    dpu_rpmu \
    dpu_mei \
    dpu_dgu \
    dpu_ltu \
    dpu_local \
    dpu_ecr \
    dpu_bridge \
    system_test

common.file = common/acc20_common.pro
dpu_esu.file = dpu_esu/dpu_esu.pro
dpu_rpmu.file = dpu_rpmu/dpu_rpmu.pro
dpu_mei.file = dpu_mei/dpu_mei.pro
dpu_dgu.file = dpu_dgu/dpu_dgu.pro
dpu_ltu.file = dpu_ltu/dpu_ltu.pro
dpu_local.file = dpu_local/dpu_local.pro
dpu_ecr.file = dpu_ecr/dpu_ecr.pro
dpu_bridge.file = dpu_bridge/dpu_bridge.pro
system_test.file = system_test/system_test.pro

dpu_esu.depends = common
dpu_rpmu.depends = common
dpu_mei.depends = common
dpu_dgu.depends = common
dpu_ltu.depends = common
dpu_local.depends = common
dpu_ecr.depends = common
dpu_bridge.depends = common
system_test.depends = common
