/*
 * @file test_bridge_dpu.cpp
 * @brief 驾驶台DPU测试实现
 *
 * 测试驾驶台ACP节点的各项功能
 */
#include "test_bridge_dpu.h"
#include "../src/can_bus_simulator.h"
#include "../src/dpu_node_simulator.h"

#include <QDebug>
#include <QTest>
#include <QSignalSpy>
#include <cstring>

// ============================================================
// 驾驶台DPU初始化测试
// ============================================================

void TestBridgeDpu::testBridgeInitialization()
{
    CanBusSimulator bus;
    DpuNodeSimulator acp(NODE_ACP);

    acp.setCanBus(&bus);
    bool ok = acp.initialize();

    QVERIFY2(ok, "驾驶台ACP节点初始化应成功");
    QCOMPARE(acp.isInitialized(), true);
    QCOMPARE(acp.state().nodeState, DPU_ACTIVE);

    qDebug() << "[PASS] 驾驶台DPU初始化测试通过";
}

// ============================================================
// 车钟数据发送测试
// ============================================================

void TestBridgeDpu::testBridgeTelegraphSend()
{
    CanBusSimulator bus;
    DpuNodeSimulator acp(NODE_ACP);

    acp.setCanBus(&bus);
    acp.initialize();

    // 发送车钟数据
    CanMsgTelegraph msg;
    std::memset(&msg, 0, sizeof(msg));
    msg.leverPosition = 72;
    msg.gear = static_cast<uint8_t>(TG_HALF_AHEAD);
    msg.auxState = static_cast<uint8_t>(AUX_NAV);
    msg.inCommand = 1;

    CanFrame frame;
    frame.from(msg);
    frame.id = CanFrame::makeCanId(CAN_FUNC_TELEGRAPH, NODE_ACP,
                                    NODE_BROADCAST);
    acp.sendFrame(frame);

    // 验证帧已发送
    QCOMPARE(acp.sentFrameCount(CAN_FUNC_TELEGRAPH), 1);
    QCOMPARE(acp.sentFrameCount(CAN_FUNC_HEARTBEAT) > 0, true); // 心跳帧

    // 验证帧内容
    CanFrame last = acp.lastSentFrame(CAN_FUNC_TELEGRAPH);
    QCOMPARE(last.as<CanMsgTelegraph>().leverPosition, static_cast<int16_t>(72));
    QCOMPARE(last.as<CanMsgTelegraph>().gear, static_cast<uint8_t>(TG_HALF_AHEAD));

    qDebug() << "[PASS] 车钟数据发送测试通过";
}

// ============================================================
// 控制权请求测试
// ============================================================

void TestBridgeDpu::testBridgeControlRequest()
{
    CanBusSimulator bus;
    DpuNodeSimulator acp(NODE_ACP);
    DpuNodeSimulator pbt(NODE_PBT);

    acp.setCanBus(&bus);
    pbt.setCanBus(&bus);
    bus.registerNode(NODE_ACP, &acp);
    bus.registerNode(NODE_PBT, &pbt);

    acp.initialize();
    pbt.initialize();

    // 发送控制权切换请求: Bridge -> ECR
    CanMsgTransferReq req;
    std::memset(&req, 0, sizeof(req));
    req.fromPosition = static_cast<uint8_t>(CONTROL_BRIDGE);
    req.toPosition   = static_cast<uint8_t>(CONTROL_ECR);
    req.requestType  = 0; // 请求

    CanFrame frame;
    frame.from(req);
    frame.id = CanFrame::makeCanId(CAN_FUNC_TRANSFER_REQ, NODE_ACP,
                                    NODE_BROADCAST);
    acp.sendFrame(frame);

    // 验证PBT节点收到控制权切换请求
    QCOMPARE(pbt.receivedFrameCount(CAN_FUNC_TRANSFER_REQ) > 0, true);

    qDebug() << "[PASS] 控制权请求测试通过";
}

// ============================================================
// 心跳发送测试
// ============================================================

void TestBridgeDpu::testBridgeHeartbeat()
{
    CanBusSimulator bus;
    DpuNodeSimulator acp(NODE_ACP);

    acp.setCanBus(&bus);
    acp.initialize();

    // 等待几个心跳周期
    QTest::qWait(350);

    // 验证心跳帧已发送
    int hbCount = acp.sentFrameCount(CAN_FUNC_HEARTBEAT);
    QVERIFY2(hbCount >= 2, "应至少发送2个心跳帧");

    // 验证最后一个心跳帧
    CanFrame lastHb = acp.lastSentFrame(CAN_FUNC_HEARTBEAT);
    QCOMPARE(lastHb.as<CanMsgHeartbeat>().nodeId, static_cast<uint8_t>(NODE_ACP));

    qDebug() << "[PASS] 心跳发送测试通过 (心跳数:" << hbCount << ")";
}
