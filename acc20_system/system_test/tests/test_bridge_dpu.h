/*
 * @file test_bridge_dpu.h
 * @brief 驾驶台DPU测试
 *
 * 测试驾驶台ACP节点的初始化、车钟发送、控制权请求等功能
 */
#ifndef TEST_BRIDGE_DPU_H
#define TEST_BRIDGE_DPU_H

#include <QObject>

class CanBusSimulator;
class DpuNodeSimulator;

/// 驾驶台DPU测试类
class TestBridgeDpu : public QObject {
    Q_OBJECT

private slots:
    /// 驾驶台DPU初始化测试
    void testBridgeInitialization();

    /// 车钟数据发送测试
    void testBridgeTelegraphSend();

    /// 控制权请求测试
    void testBridgeControlRequest();

    /// 心跳发送测试
    void testBridgeHeartbeat();

private:
    CanBusSimulator *m_bus;
    DpuNodeSimulator *m_acp;
};

#endif // TEST_BRIDGE_DPU_H
