/*
 * @file test_esu_dpu.cpp
 * @brief 安全单元DPU测试实现
 *
 * 测试ESU节点的各项功能
 */
#include "test_esu_dpu.h"
#include "../src/can_bus_simulator.h"
#include "../src/dpu_node_simulator.h"

#include <QDebug>
#include <QTest>
#include <cstring>

// ============================================================
// 安全单元DPU初始化测试
// ============================================================

void TestEsuDpu::testEsuInitialization()
{
    CanBusSimulator bus;
    DpuNodeSimulator esu(NODE_ESU);

    esu.setCanBus(&bus);
    bool ok = esu.initialize();

    QVERIFY2(ok, "安全单元ESU节点初始化应成功");
    QCOMPARE(esu.isInitialized(), true);
    QCOMPARE(esu.state().nodeState, DPU_ACTIVE);

    qDebug() << "[PASS] 安全单元DPU初始化测试通过";
}

// ============================================================
// 超速保护触发测试
// ============================================================

void TestEsuDpu::testEsuOverspeed()
{
    CanBusSimulator bus;
    DpuNodeSimulator esu(NODE_ESU);
    DpuNodeSimulator acp(NODE_ACP);

    esu.setCanBus(&bus);
    acp.setCanBus(&bus);
    bus.registerNode(NODE_ESU, &esu);
    bus.registerNode(NODE_ACP, &acp);

    esu.initialize();
    acp.initialize();

    // ESU发送超速报警 (故障停车级别)
    CanMsgAlarm alarm;
    std::memset(&alarm, 0, sizeof(alarm));
    alarm.alarmId = 0x0001; // 超速报警ID
    alarm.alarmType = static_cast<uint8_t>(ALARM_SHUT_DOWN);
    alarm.alarmState = 1; // 激活
    alarm.cancellable = 0; // 不可取消

    CanFrame frame;
    frame.from(alarm);
    frame.id = CanFrame::makeCanId(CAN_FUNC_ALARM_DATA, NODE_ESU,
                                    NODE_BROADCAST);
    esu.sendFrame(frame);

    // 验证ACP收到报警
    QCOMPARE(acp.receivedFrameCount(CAN_FUNC_ALARM_DATA) >= 1, true);
    QCOMPARE(acp.receivedFrames().last().as<CanMsgAlarm>().alarmId,
             static_cast<uint16_t>(0x0001));
    QCOMPARE(acp.receivedFrames().last().as<CanMsgAlarm>().alarmType,
             static_cast<uint8_t>(ALARM_SHUT_DOWN));
    QCOMPARE(acp.receivedFrames().last().as<CanMsgAlarm>().alarmState, 1);

    // 发送报警清除
    alarm.alarmState = 0;
    CanFrame frame2;
    frame2.from(alarm);
    frame2.id = CanFrame::makeCanId(CAN_FUNC_ALARM_DATA, NODE_ESU,
                                    NODE_BROADCAST);
    esu.sendFrame(frame2);

    QCOMPARE(acp.receivedFrameCount(CAN_FUNC_ALARM_DATA) >= 2, true);

    qDebug() << "[PASS] 超速保护触发测试通过";
}

// ============================================================
// 故障降速触发测试
// ============================================================

void TestEsuDpu::testEsuSlowdown()
{
    CanBusSimulator bus;
    DpuNodeSimulator esu(NODE_ESU);
    DpuNodeSimulator acp(NODE_ACP);

    esu.setCanBus(&bus);
    acp.setCanBus(&bus);
    bus.registerNode(NODE_ESU, &esu);
    bus.registerNode(NODE_ACP, &acp);

    esu.initialize();
    acp.initialize();

    // ESU发送故障降速报警
    CanMsgAlarm alarm;
    std::memset(&alarm, 0, sizeof(alarm));
    alarm.alarmId = 0x0002; // 降速报警ID
    alarm.alarmType = static_cast<uint8_t>(ALARM_SLOW_DOWN);
    alarm.alarmState = 1;
    alarm.cancellable = 1; // 可取消

    CanFrame frame;
    frame.from(alarm);
    frame.id = CanFrame::makeCanId(CAN_FUNC_ALARM_DATA, NODE_ESU,
                                    NODE_BROADCAST);
    esu.sendFrame(frame);

    QCOMPARE(acp.receivedFrameCount(CAN_FUNC_ALARM_DATA) >= 1, true);
    QCOMPARE(acp.receivedFrames().last().as<CanMsgAlarm>().alarmType,
             static_cast<uint8_t>(ALARM_SLOW_DOWN));

    qDebug() << "[PASS] 故障降速触发测试通过";
}

// ============================================================
// 故障停车触发测试
// ============================================================

void TestEsuDpu::testEsuShutdown()
{
    CanBusSimulator bus;
    DpuNodeSimulator esu(NODE_ESU);
    DpuNodeSimulator mei(NODE_MEI);

    esu.setCanBus(&bus);
    mei.setCanBus(&bus);
    bus.registerNode(NODE_ESU, &esu);
    bus.registerNode(NODE_MEI, &mei);

    esu.initialize();
    mei.initialize();

    // ESU发送紧急停车命令到MEI
    CanMsgEngineCmd cmd;
    std::memset(&cmd, 0, sizeof(cmd));
    cmd.commandType = static_cast<uint8_t>(CMD_ESTOP);

    CanFrame frame;
    frame.from(cmd);
    frame.id = CanFrame::makeCanId(CAN_FUNC_ENGINE_CMD, NODE_ESU,
                                    NODE_MEI);
    esu.sendFrame(frame);

    QCOMPARE(mei.receivedFrameCount(CAN_FUNC_ENGINE_CMD) >= 1, true);
    QCOMPARE(mei.receivedFrames().last().as<CanMsgEngineCmd>().commandType,
             static_cast<uint8_t>(CMD_ESTOP));

    qDebug() << "[PASS] 故障停车触发测试通过";
}

// ============================================================
// 报警广播测试
// ============================================================

void TestEsuDpu::testEsuAlarmBroadcast()
{
    CanBusSimulator bus;
    DpuNodeSimulator esu(NODE_ESU);
    DpuNodeSimulator acp(NODE_ACP);
    DpuNodeSimulator dgu(NODE_DGU);

    esu.setCanBus(&bus);
    acp.setCanBus(&bus);
    dgu.setCanBus(&bus);
    bus.registerNode(NODE_ESU, &esu);
    bus.registerNode(NODE_ACP, &acp);
    bus.registerNode(NODE_DGU, &dgu);

    esu.initialize();
    acp.initialize();
    dgu.initialize();

    // ESU广播报警
    CanMsgAlarm alarm;
    std::memset(&alarm, 0, sizeof(alarm));
    alarm.alarmId = 0x0003;
    alarm.alarmType = static_cast<uint8_t>(ALARM_WARNING);
    alarm.alarmState = 1;

    CanFrame frame;
    frame.from(alarm);
    frame.id = CanFrame::makeCanId(CAN_FUNC_ALARM_DATA, NODE_ESU,
                                    NODE_BROADCAST);
    esu.sendFrame(frame);

    // 验证所有节点都收到广播
    QCOMPARE(acp.receivedFrameCount(CAN_FUNC_ALARM_DATA) >= 1, true);
    QCOMPARE(dgu.receivedFrameCount(CAN_FUNC_ALARM_DATA) >= 1, true);

    qDebug() << "[PASS] 报警广播测试通过";
}
