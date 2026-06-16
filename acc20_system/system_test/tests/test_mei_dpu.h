/*
 * @file test_mei_dpu.h
 * @brief 主机接口DPU测试
 *
 * 测试MEI节点的初始化、起动/停车/换向逻辑
 */
#ifndef TEST_MEI_DPU_H
#define TEST_MEI_DPU_H

#include <QObject>

/// 主机接口DPU测试类
class TestMeiDpu : public QObject {
    Q_OBJECT

private slots:
    /// 主机接口DPU初始化测试
    void testMeiInitialization();

    /// 主机起动/停车逻辑测试
    void testMeiStartStop();

    /// 主机换向逻辑测试
    void testMeiReverse();

    /// 压力数据发送测试
    void testMeiPressureData();
};

#endif // TEST_MEI_DPU_H
