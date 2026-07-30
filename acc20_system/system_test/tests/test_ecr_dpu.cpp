/*
 * @file test_ecr_dpu.cpp
 * @brief 集控室DPU测试实现
 *
 * 测试集控室 MPP 节点的各项功能
 */
#include "test_ecr_dpu.h"
#include "../src/can_bus_simulator.h"
#include "../src/dpu_node_simulator.h"

#include <QDebug>
#include <QTest>
#include <cstring>

// ============================================================
// 集控室DPU初始化测试
// ============================================================

void TestEcrDpu::testEcrInitialization()
{
    CanBusSimulator bus;
    DpuNodeSimulator pbt(NODE_MPP);

    pbt.setCanBus(&bus);
    bool ok = pbt.initialize();

    QVERIFY2(ok, "集控室PBT节点初始化应成功");
    QCOMPARE(pbt.isInitialized(), true);
    QCOMPARE(pbt.state().nodeState, DPU_ACTIVE);

    qDebug() << "[PASS] 集控室DPU初始化测试通过";
}

// ============================================================
// 集控室操作测试
// ============================================================

void TestEcrDpu::testEcrOperation()
{
    CanBusSimulator bus;
    DpuNodeSimulator pbt(NODE_MPP);
    DpuNodeSimulator mei(NODE_MEI);

    pbt.setCanBus(&bus);
    mei.setCanBus(&bus);
    bus.registerNode(NODE_MPP, &pbt);
    bus.registerNode(NODE_MEI, &mei);

    pbt.initialize();
    mei.initialize();

    // 模拟集控室发送主机控制命令
    CanMsgEngineCmd cmd;
    std::memset(&cmd, 0, sizeof(cmd));
    cmd.commandType = static_cast<uint8_t>(CMD_START);
    cmd.targetRpm   = 30;

    CanFrame frame;
    frame.from(cmd);
    frame.id = CanFrame::makeCanId(CAN_FUNC_ENGINE_CMD, NODE_MPP,
                                    NODE_MEI);
    pbt.sendFrame(frame);

    // 验证MEI节点收到命令
    QCOMPARE(mei.receivedFrameCount(CAN_FUNC_ENGINE_CMD) > 0, true);

    // 验证命令内容
    CanFrame received = mei.receivedFrames().last();
    QCOMPARE(received.as<CanMsgEngineCmd>().commandType,
             static_cast<uint8_t>(CMD_START));
    QCOMPARE(received.as<CanMsgEngineCmd>().targetRpm,
             static_cast<int16_t>(30));

    qDebug() << "[PASS] 集控室操作测试通过";
}

// ============================================================
// 集控室控制权响应测试
// ============================================================

void TestEcrDpu::testEcrControlResponse()
{
    CanBusSimulator bus;
    DpuNodeSimulator acp(NODE_ACP);
    DpuNodeSimulator pbt(NODE_MPP);

    acp.setCanBus(&bus);
    pbt.setCanBus(&bus);
    bus.registerNode(NODE_ACP, &acp);
    bus.registerNode(NODE_MPP, &pbt);

    acp.initialize();
    pbt.initialize();

    // ACP请求切换到ECR
    CanMsgTransferReq req;
    std::memset(&req, 0, sizeof(req));
    req.fromPosition = static_cast<uint8_t>(CONTROL_BRIDGE);
    req.toPosition   = static_cast<uint8_t>(CONTROL_ECR);
    req.requestType  = 0;

    CanFrame frame;
    frame.from(req);
    frame.id = CanFrame::makeCanId(CAN_FUNC_TRANSFER_REQ, NODE_ACP,
                                    NODE_BROADCAST);
    acp.sendFrame(frame);

    // PBT确认切换
    req.requestType = 1;
    CanFrame frame2;
    frame2.from(req);
    frame2.id = CanFrame::makeCanId(CAN_FUNC_TRANSFER_REQ, NODE_MPP,
                                     NODE_BROADCAST);
    pbt.sendFrame(frame2);

    // 验证ACP收到确认
    QCOMPARE(acp.receivedFrameCount(CAN_FUNC_TRANSFER_REQ) > 0, true);

    qDebug() << "[PASS] 集控室控制权响应测试通过";
}
