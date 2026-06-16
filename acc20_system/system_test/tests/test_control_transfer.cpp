/*
 * @file test_control_transfer.cpp
 * @brief 控制权切换测试实现
 *
 * 测试控制权在Bridge/ECR/Local之间的切换流程
 */
#include "test_control_transfer.h"
#include "../src/can_bus_simulator.h"
#include "../src/dpu_node_simulator.h"

#include <QDebug>
#include <QTest>
#include <cstring>

// ============================================================
// 驾驶台 -> 集控室切换测试
// ============================================================

void TestControlTransfer::testBridgeToEcr()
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

    // 1. ACP发送切换请求: Bridge -> ECR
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

    // 2. PBT确认切换
    req.requestType = 1; // 确认
    CanFrame frame2;
    frame2.from(req);
    frame2.id = CanFrame::makeCanId(CAN_FUNC_TRANSFER_REQ, NODE_PBT,
                                     NODE_BROADCAST);
    pbt.sendFrame(frame2);

    // 验证ACP收到确认
    QCOMPARE(acp.receivedFrameCount(CAN_FUNC_TRANSFER_REQ) >= 1, true);

    // 验证确认内容
    CanFrame received = acp.receivedFrames().last();
    QCOMPARE(received.as<CanMsgTransferReq>().fromPosition,
             static_cast<uint8_t>(CONTROL_BRIDGE));
    QCOMPARE(received.as<CanMsgTransferReq>().toPosition,
             static_cast<uint8_t>(CONTROL_ECR));
    QCOMPARE(received.as<CanMsgTransferReq>().requestType, 1);

    qDebug() << "[PASS] 驾驶台->集控室切换测试通过";
}

// ============================================================
// 集控室 -> 机旁切换测试
// ============================================================

void TestControlTransfer::testEcrToLocal()
{
    CanBusSimulator bus;
    DpuNodeSimulator pbt(NODE_PBT);
    DpuNodeSimulator mpp(NODE_MPP);

    pbt.setCanBus(&bus);
    mpp.setCanBus(&bus);
    bus.registerNode(NODE_PBT, &pbt);
    bus.registerNode(NODE_MPP, &mpp);

    pbt.initialize();
    mpp.initialize();

    // PBT请求切换: ECR -> Local
    CanMsgTransferReq req;
    std::memset(&req, 0, sizeof(req));
    req.fromPosition = static_cast<uint8_t>(CONTROL_ECR);
    req.toPosition   = static_cast<uint8_t>(CONTROL_LOCAL);
    req.requestType  = 0;

    CanFrame frame;
    frame.from(req);
    frame.id = CanFrame::makeCanId(CAN_FUNC_TRANSFER_REQ, NODE_PBT,
                                    NODE_BROADCAST);
    pbt.sendFrame(frame);

    // MPP确认
    req.requestType = 1;
    CanFrame frame2;
    frame2.from(req);
    frame2.id = CanFrame::makeCanId(CAN_FUNC_TRANSFER_REQ, NODE_MPP,
                                     NODE_BROADCAST);
    mpp.sendFrame(frame2);

    QCOMPARE(pbt.receivedFrameCount(CAN_FUNC_TRANSFER_REQ) >= 1, true);

    qDebug() << "[PASS] 集控室->机旁切换测试通过";
}

// ============================================================
// 机旁强制切换测试
// ============================================================

void TestControlTransfer::testLocalOverride()
{
    CanBusSimulator bus;
    DpuNodeSimulator mpp(NODE_MPP);
    DpuNodeSimulator acp(NODE_ACP);
    DpuNodeSimulator pbt(NODE_PBT);

    mpp.setCanBus(&bus);
    acp.setCanBus(&bus);
    pbt.setCanBus(&bus);
    bus.registerNode(NODE_MPP, &mpp);
    bus.registerNode(NODE_ACP, &acp);
    bus.registerNode(NODE_PBT, &pbt);

    mpp.initialize();
    acp.initialize();
    pbt.initialize();

    // 机旁强制切换 (最高优先级, 不需要确认)
    CanMsgTransferReq req;
    std::memset(&req, 0, sizeof(req));
    req.fromPosition = static_cast<uint8_t>(CONTROL_BRIDGE);
    req.toPosition   = static_cast<uint8_t>(CONTROL_LOCAL);
    req.requestType  = 0;

    CanFrame frame;
    frame.from(req);
    frame.id = CanFrame::makeCanId(CAN_FUNC_TRANSFER_REQ, NODE_MPP,
                                    NODE_BROADCAST);
    mpp.sendFrame(frame);

    // 验证ACP和PBT都收到强制切换消息
    QCOMPARE(acp.receivedFrameCount(CAN_FUNC_TRANSFER_REQ) >= 1, true);
    QCOMPARE(pbt.receivedFrameCount(CAN_FUNC_TRANSFER_REQ) >= 1, true);

    // 验证消息来源是MPP
    QCOMPARE(acp.receivedFrames().last().sourceNode(), NODE_MPP);

    qDebug() << "[PASS] 机旁强制切换测试通过";
}

// ============================================================
// 控制权切换拒绝测试
// ============================================================

void TestControlTransfer::testTransferReject()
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

    // ACP请求切换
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

    // PBT拒绝切换
    req.requestType = 2; // 拒绝
    CanFrame frame2;
    frame2.from(req);
    frame2.id = CanFrame::makeCanId(CAN_FUNC_TRANSFER_REQ, NODE_PBT,
                                     NODE_BROADCAST);
    pbt.sendFrame(frame2);

    // 验证ACP收到拒绝
    QCOMPARE(acp.receivedFrameCount(CAN_FUNC_TRANSFER_REQ) >= 1, true);
    QCOMPARE(acp.receivedFrames().last().as<CanMsgTransferReq>().requestType, 2);

    qDebug() << "[PASS] 控制权切换拒绝测试通过";
}

// ============================================================
// 完整切换流程测试
// ============================================================

void TestControlTransfer::testFullTransferCycle()
{
    CanBusSimulator bus;
    DpuNodeSimulator acp(NODE_ACP);
    DpuNodeSimulator pbt(NODE_PBT);
    DpuNodeSimulator mpp(NODE_MPP);

    acp.setCanBus(&bus);
    pbt.setCanBus(&bus);
    mpp.setCanBus(&bus);
    bus.registerNode(NODE_ACP, &acp);
    bus.registerNode(NODE_PBT, &pbt);
    bus.registerNode(NODE_MPP, &mpp);

    acp.initialize();
    pbt.initialize();
    mpp.initialize();

    // Step 1: Bridge -> ECR
    {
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

        req.requestType = 1;
        CanFrame frame2;
        frame2.from(req);
        frame2.id = CanFrame::makeCanId(CAN_FUNC_TRANSFER_REQ, NODE_PBT,
                                         NODE_BROADCAST);
        pbt.sendFrame(frame2);
    }

    // Step 2: ECR -> Local
    {
        CanMsgTransferReq req;
        std::memset(&req, 0, sizeof(req));
        req.fromPosition = static_cast<uint8_t>(CONTROL_ECR);
        req.toPosition   = static_cast<uint8_t>(CONTROL_LOCAL);
        req.requestType  = 0;

        CanFrame frame;
        frame.from(req);
        frame.id = CanFrame::makeCanId(CAN_FUNC_TRANSFER_REQ, NODE_PBT,
                                        NODE_BROADCAST);
        pbt.sendFrame(frame);

        req.requestType = 1;
        CanFrame frame2;
        frame2.from(req);
        frame2.id = CanFrame::makeCanId(CAN_FUNC_TRANSFER_REQ, NODE_MPP,
                                         NODE_BROADCAST);
        mpp.sendFrame(frame2);
    }

    // Step 3: Local -> Bridge (通过MPP直接切换)
    {
        CanMsgTransferReq req;
        std::memset(&req, 0, sizeof(req));
        req.fromPosition = static_cast<uint8_t>(CONTROL_LOCAL);
        req.toPosition   = static_cast<uint8_t>(CONTROL_BRIDGE);
        req.requestType  = 0;

        CanFrame frame;
        frame.from(req);
        frame.id = CanFrame::makeCanId(CAN_FUNC_TRANSFER_REQ, NODE_MPP,
                                        NODE_BROADCAST);
        mpp.sendFrame(frame);

        req.requestType = 1;
        CanFrame frame2;
        frame2.from(req);
        frame2.id = CanFrame::makeCanId(CAN_FUNC_TRANSFER_REQ, NODE_ACP,
                                         NODE_BROADCAST);
        acp.sendFrame(frame2);
    }

    // 验证所有节点都参与了完整的切换流程
    QCOMPARE(acp.receivedFrameCount(CAN_FUNC_TRANSFER_REQ) >= 2, true);
    QCOMPARE(pbt.receivedFrameCount(CAN_FUNC_TRANSFER_REQ) >= 2, true);
    QCOMPARE(mpp.receivedFrameCount(CAN_FUNC_TRANSFER_REQ) >= 2, true);

    qDebug() << "[PASS] 完整切换流程测试通过 (Bridge->ECR->Local->Bridge)";
}
