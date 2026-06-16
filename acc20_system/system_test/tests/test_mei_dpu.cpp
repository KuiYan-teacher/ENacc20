/*
 * @file test_mei_dpu.cpp
 * @brief 主机接口DPU测试实现
 *
 * 测试MEI节点的各项功能
 */
#include "test_mei_dpu.h"
#include "../src/can_bus_simulator.h"
#include "../src/dpu_node_simulator.h"

#include <QDebug>
#include <QTest>
#include <cstring>

// ============================================================
// 主机接口DPU初始化测试
// ============================================================

void TestMeiDpu::testMeiInitialization()
{
    CanBusSimulator bus;
    DpuNodeSimulator mei(NODE_MEI);

    mei.setCanBus(&bus);
    bool ok = mei.initialize();

    QVERIFY2(ok, "主机接口MEI节点初始化应成功");
    QCOMPARE(mei.isInitialized(), true);
    QCOMPARE(mei.state().nodeState, DPU_ACTIVE);

    qDebug() << "[PASS] 主机接口DPU初始化测试通过";
}

// ============================================================
// 主机起动/停车逻辑测试
// ============================================================

void TestMeiDpu::testMeiStartStop()
{
    CanBusSimulator bus;
    DpuNodeSimulator acp(NODE_ACP);
    DpuNodeSimulator mei(NODE_MEI);

    acp.setCanBus(&bus);
    mei.setCanBus(&bus);
    bus.registerNode(NODE_ACP, &acp);
    bus.registerNode(NODE_MEI, &mei);

    acp.initialize();
    mei.initialize();

    // 1. 发送起动命令
    CanMsgEngineCmd cmd;
    std::memset(&cmd, 0, sizeof(cmd));
    cmd.commandType = static_cast<uint8_t>(CMD_START);
    cmd.targetRpm   = 30;

    CanFrame frame;
    frame.from(cmd);
    frame.id = CanFrame::makeCanId(CAN_FUNC_ENGINE_CMD, NODE_ACP,
                                    NODE_MEI);
    acp.sendFrame(frame);

    QCOMPARE(mei.receivedFrameCount(CAN_FUNC_ENGINE_CMD) >= 1, true);
    QCOMPARE(mei.receivedFrames().last().as<CanMsgEngineCmd>().commandType,
             static_cast<uint8_t>(CMD_START));

    // 2. 发送停车命令
    std::memset(&cmd, 0, sizeof(cmd));
    cmd.commandType = static_cast<uint8_t>(CMD_STOP);

    CanFrame frame2;
    frame2.from(cmd);
    frame2.id = CanFrame::makeCanId(CAN_FUNC_ENGINE_CMD, NODE_ACP,
                                     NODE_MEI);
    acp.sendFrame(frame2);

    QCOMPARE(mei.receivedFrameCount(CAN_FUNC_ENGINE_CMD) >= 2, true);
    QCOMPARE(mei.receivedFrames().last().as<CanMsgEngineCmd>().commandType,
             static_cast<uint8_t>(CMD_STOP));

    // 3. 发送紧急停车命令
    std::memset(&cmd, 0, sizeof(cmd));
    cmd.commandType = static_cast<uint8_t>(CMD_ESTOP);

    CanFrame frame3;
    frame3.from(cmd);
    frame3.id = CanFrame::makeCanId(CAN_FUNC_ENGINE_CMD, NODE_ACP,
                                     NODE_BROADCAST);
    acp.sendFrame(frame3);

    QCOMPARE(mei.receivedFrameCount(CAN_FUNC_ENGINE_CMD) >= 3, true);

    qDebug() << "[PASS] 主机起动/停车逻辑测试通过";
}

// ============================================================
// 主机换向逻辑测试
// ============================================================

void TestMeiDpu::testMeiReverse()
{
    CanBusSimulator bus;
    DpuNodeSimulator acp(NODE_ACP);
    DpuNodeSimulator mei(NODE_MEI);

    acp.setCanBus(&bus);
    mei.setCanBus(&bus);
    bus.registerNode(NODE_ACP, &acp);
    bus.registerNode(NODE_MEI, &mei);

    acp.initialize();
    mei.initialize();

    // 发送换向命令
    CanMsgEngineCmd cmd;
    std::memset(&cmd, 0, sizeof(cmd));
    cmd.commandType = static_cast<uint8_t>(CMD_REVERSE);
    cmd.targetDirection = 1; // 倒车

    CanFrame frame;
    frame.from(cmd);
    frame.id = CanFrame::makeCanId(CAN_FUNC_ENGINE_CMD, NODE_ACP,
                                    NODE_MEI);
    acp.sendFrame(frame);

    QCOMPARE(mei.receivedFrameCount(CAN_FUNC_ENGINE_CMD) >= 1, true);
    QCOMPARE(mei.receivedFrames().last().as<CanMsgEngineCmd>().commandType,
             static_cast<uint8_t>(CMD_REVERSE));

    qDebug() << "[PASS] 主机换向逻辑测试通过";
}

// ============================================================
// 压力数据发送测试
// ============================================================

void TestMeiDpu::testMeiPressureData()
{
    CanBusSimulator bus;
    DpuNodeSimulator mei(NODE_MEI);
    DpuNodeSimulator acp(NODE_ACP);

    mei.setCanBus(&bus);
    acp.setCanBus(&bus);
    bus.registerNode(NODE_MEI, &mei);
    bus.registerNode(NODE_ACP, &acp);

    mei.initialize();
    acp.initialize();

    // MEI发送压力数据
    CanMsgPressure pressure;
    std::memset(&pressure, 0, sizeof(pressure));
    pressure.startAirPressure = 30;  // 30 bar
    pressure.scavengePressure = 2;
    pressure.status = 1;

    CanFrame frame;
    frame.from(pressure);
    frame.id = CanFrame::makeCanId(CAN_FUNC_PRESSURE_DATA, NODE_MEI,
                                    NODE_BROADCAST);
    mei.sendFrame(frame);

    // 验证ACP收到压力数据
    QCOMPARE(acp.receivedFrameCount(CAN_FUNC_PRESSURE_DATA) >= 1, true);
    QCOMPARE(acp.receivedFrames().last().as<CanMsgPressure>().startAirPressure,
             static_cast<int16_t>(30));

    qDebug() << "[PASS] 压力数据发送测试通过";
}
