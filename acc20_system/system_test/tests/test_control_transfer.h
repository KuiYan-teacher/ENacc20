/*
 * @file test_control_transfer.h
 * @brief 控制权切换测试
 *
 * 测试控制权在Bridge/ECR/Local之间的切换流程
 * 包括正常切换和机旁强制切换
 */
#ifndef TEST_CONTROL_TRANSFER_H
#define TEST_CONTROL_TRANSFER_H

#include <QObject>

/// 控制权切换测试类
class TestControlTransfer : public QObject {
    Q_OBJECT

private slots:
    /// 驾驶台 -> 集控室切换测试
    void testBridgeToEcr();

    /// 集控室 -> 机旁切换测试
    void testEcrToLocal();

    /// 机旁强制切换测试
    void testLocalOverride();

    /// 控制权切换拒绝测试
    void testTransferReject();

    /// 完整切换流程测试 (Bridge -> ECR -> Local -> Bridge)
    void testFullTransferCycle();
};

#endif // TEST_CONTROL_TRANSFER_H
