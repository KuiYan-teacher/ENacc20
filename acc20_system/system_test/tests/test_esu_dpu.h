/*
 * @file test_esu_dpu.h
 * @brief 安全单元DPU测试
 *
 * 测试ESU节点的初始化、超速保护、故障降速/停车等功能
 */
#ifndef TEST_ESU_DPU_H
#define TEST_ESU_DPU_H

#include <QObject>

/// 安全单元DPU测试类
class TestEsuDpu : public QObject {
    Q_OBJECT

private slots:
    /// 安全单元DPU初始化测试
    void testEsuInitialization();

    /// 超速保护触发测试
    void testEsuOverspeed();

    /// 故障降速触发测试
    void testEsuSlowdown();

    /// 故障停车触发测试
    void testEsuShutdown();

    /// 报警广播测试
    void testEsuAlarmBroadcast();
};

#endif // TEST_ESU_DPU_H
