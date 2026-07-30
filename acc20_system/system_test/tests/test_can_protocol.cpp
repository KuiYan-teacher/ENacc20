/*
 * @file test_can_protocol.cpp
 * @brief CAN协议测试实现
 *
 * 测试CAN协议的编解码、消息结构体、工具函数等
 */
#include "test_can_protocol.h"
#include "control_authority.h"
#include "can_interface.h"

#include <QDebug>
#include <QTest>
#include <cstring>

// ============================================================
// CAN ID编码/解码测试
// ============================================================

void TestCanProtocol::testCanIdEncoding()
{
    // 测试1: 车钟数据 CAN ID 编码
    uint32_t id = CanFrame::makeCanId(CAN_FUNC_TELEGRAPH, NODE_LTU,
                                       NODE_BROADCAST, 0);
    QVERIFY2(id != 0, "CAN ID不应为0");

    // 验证解码
    CanFunctionType func = static_cast<CanFunctionType>((id >> 21) & 0xFF);
    DpuNodeId src = static_cast<DpuNodeId>((id >> 13) & 0xFF);
    DpuNodeId dst = static_cast<DpuNodeId>((id >> 5) & 0xFF);
    uint8_t sub = static_cast<uint8_t>(id & 0x1F);

    QCOMPARE(func, CAN_FUNC_TELEGRAPH);
    QCOMPARE(src, NODE_LTU);
    QCOMPARE(dst, NODE_BROADCAST);
    QCOMPARE(sub, 0);

    // 测试2: 主机控制命令 CAN ID
    uint32_t id2 = CanFrame::makeCanId(CAN_FUNC_ENGINE_CMD, NODE_ACP,
                                        NODE_MEI, 3);
    QCOMPARE(static_cast<CanFunctionType>((id2 >> 21) & 0xFF), CAN_FUNC_ENGINE_CMD);
    QCOMPARE(static_cast<DpuNodeId>((id2 >> 13) & 0xFF), NODE_ACP);
    QCOMPARE(static_cast<DpuNodeId>((id2 >> 5) & 0xFF), NODE_MEI);
    QCOMPARE(static_cast<uint8_t>(id2 & 0x1F), 3);

    // 测试3: 子类型最大值
    uint32_t id3 = CanFrame::makeCanId(CAN_FUNC_STATUS_DATA, NODE_ESU,
                                        NODE_BROADCAST, 31);
    QCOMPARE(static_cast<uint8_t>(id3 & 0x1F), 31);

    qDebug() << "[PASS] CAN ID编码/解码测试通过";
}

// ============================================================
// CAN帧数据负载打包/解包测试
// ============================================================

void TestCanProtocol::testCanFramePayload()
{
    // 测试车钟数据打包/解包
    CanMsgTelegraph msg;
    std::memset(&msg, 0, sizeof(msg));
    msg.leverPosition = 96;
    msg.gear = static_cast<uint8_t>(TG_FULL_AHEAD);
    msg.auxState = static_cast<uint8_t>(AUX_NAV);
    msg.inCommand = 1;

    CanFrame frame;
    frame.from(msg);

    QCOMPARE(frame.dlc, static_cast<uint8_t>(sizeof(CanMsgTelegraph)));
    QCOMPARE(frame.as<CanMsgTelegraph>().leverPosition, static_cast<int16_t>(96));
    QCOMPARE(frame.as<CanMsgTelegraph>().gear, static_cast<uint8_t>(TG_FULL_AHEAD));
    QCOMPARE(frame.as<CanMsgTelegraph>().auxState, static_cast<uint8_t>(AUX_NAV));
    QCOMPARE(frame.as<CanMsgTelegraph>().inCommand, 1);

    // 测试转速数据打包/解包
    CanMsgRpm rpm;
    std::memset(&rpm, 0, sizeof(rpm));
    rpm.currentRpm = 85;
    rpm.setpointRpm = 90;
    rpm.direction = 1;
    rpm.status = 1;

    CanFrame frame2;
    frame2.from(rpm);

    QCOMPARE(frame2.as<CanMsgRpm>().currentRpm, static_cast<int16_t>(85));
    QCOMPARE(frame2.as<CanMsgRpm>().setpointRpm, static_cast<int16_t>(90));
    QCOMPARE(frame2.as<CanMsgRpm>().direction, 1);
    QCOMPARE(frame2.as<CanMsgRpm>().status, 1);

    // 测试报警数据打包/解包
    CanMsgAlarm alarm;
    std::memset(&alarm, 0, sizeof(alarm));
    alarm.alarmId = 0x0100;
    alarm.alarmType = static_cast<uint8_t>(ALARM_SHUT_DOWN);
    alarm.alarmState = 1;
    alarm.cancellable = 0;

    CanFrame frame3;
    frame3.from(alarm);

    QCOMPARE(frame3.as<CanMsgAlarm>().alarmId, static_cast<uint16_t>(0x0100));
    QCOMPARE(frame3.as<CanMsgAlarm>().alarmType, static_cast<uint8_t>(ALARM_SHUT_DOWN));

    qDebug() << "[PASS] CAN帧数据负载打包/解包测试通过";
}

// ============================================================
// CAN消息结构体大小和对齐测试
// ============================================================

void TestCanProtocol::testCanMessageStructures()
{
    // 所有CAN消息结构体必须为8字节
    QCOMPARE(static_cast<int>(sizeof(CanMsgRpm)), 8);
    QCOMPARE(static_cast<int>(sizeof(CanMsgPressure)), 8);
    QCOMPARE(static_cast<int>(sizeof(CanMsgFuel)), 8);
    QCOMPARE(static_cast<int>(sizeof(CanMsgStatus)), 8);
    QCOMPARE(static_cast<int>(sizeof(CanMsgAlarm)), 8);
    QCOMPARE(static_cast<int>(sizeof(CanMsgTelegraph)), 8);
    QCOMPARE(static_cast<int>(sizeof(CanMsgTransferReq)), 8);
    QCOMPARE(static_cast<int>(sizeof(CanMsgHeartbeat)), 8);
    QCOMPARE(static_cast<int>(sizeof(CanMsgEngineCmd)), 8);

    // CanFrame 是进程内对象，ABI 允许尾部对齐；线上格式只由 id/dlc/data 定义。
    QVERIFY(static_cast<int>(sizeof(CanFrame)) >= 13);

    qDebug() << "[PASS] CAN消息结构体大小和对齐测试通过";
}

// ============================================================
// 挡位转换函数测试
// ============================================================

void TestCanProtocol::testGearConversion()
{
    // 标称转速测试
    QCOMPARE(gearNominalRpm(TG_NAV_FULL), 120);
    QCOMPARE(gearNominalRpm(TG_FULL_AHEAD), 96);
    QCOMPARE(gearNominalRpm(TG_HALF_AHEAD), 72);
    QCOMPARE(gearNominalRpm(TG_SLOW_AHEAD), 48);
    QCOMPARE(gearNominalRpm(TG_DEAD_SLOW_AHEAD), 24);
    QCOMPARE(gearNominalRpm(TG_STOP), 0);
    QCOMPARE(gearNominalRpm(TG_DEAD_SLOW_ASTERN), -24);
    QCOMPARE(gearNominalRpm(TG_SLOW_ASTERN), -48);
    QCOMPARE(gearNominalRpm(TG_HALF_ASTERN), -72);
    QCOMPARE(gearNominalRpm(TG_FULL_ASTERN), -96);
    QCOMPARE(gearNominalRpm(TG_EMERG_ASTERN), -120);

    // 方向测试
    QCOMPARE(gearDirection(TG_NAV_FULL), 1);
    QCOMPARE(gearDirection(TG_DEAD_SLOW_AHEAD), 1);
    QCOMPARE(gearDirection(TG_STOP), 0);
    QCOMPARE(gearDirection(TG_DEAD_SLOW_ASTERN), -1);
    QCOMPARE(gearDirection(TG_EMERG_ASTERN), -1);

    // 挡位名称测试 (中文)
    QCOMPARE(gearNameCN(TG_NAV_FULL), QStringLiteral("海上全速"));
    QCOMPARE(gearNameCN(TG_STOP), QStringLiteral("停车"));
    QCOMPARE(gearNameCN(TG_EMERG_ASTERN), QStringLiteral("应急倒车"));

    // 挡位名称测试 (英文)
    QCOMPARE(gearNameShort(TG_NAV_FULL), QStringLiteral("N.Full"));
    QCOMPARE(gearNameShort(TG_STOP), QStringLiteral("Stop"));
    QCOMPARE(gearNameShort(TG_EMERG_ASTERN), QStringLiteral("E.Astern"));

    qDebug() << "[PASS] 挡位转换函数测试通过";
}

// ============================================================
// 工具函数测试
// ============================================================

void TestCanProtocol::testUtilityFunctions()
{
    // 节点名称测试
    QCOMPARE(dpuNodeName(NODE_ESU), QStringLiteral("ESU"));
    QCOMPARE(dpuNodeName(NODE_LTU), QStringLiteral("LTU"));
    QCOMPARE(dpuNodeName(NODE_ACP), QStringLiteral("ACP"));
    QCOMPARE(dpuNodeName(NODE_LCP), QStringLiteral("LCP"));
    QCOMPARE(dpuNodeName(NODE_BROADCAST), QStringLiteral("BROADCAST"));

    // 节点状态测试
    QCOMPARE(dpuStateString(DPU_NOT_READY), QStringLiteral("Not Ready"));
    QCOMPARE(dpuStateString(DPU_ACTIVE), QStringLiteral("Active"));
    QCOMPARE(dpuStateString(DPU_FAULT), QStringLiteral("Fault"));

    // CAN总线状态测试
    QCOMPARE(canBusStateString(CAN_BUS_ACTIVE), QStringLiteral("Active"));
    QCOMPARE(canBusStateString(CAN_BUS_FAULT), QStringLiteral("Fault"));

    // 控制位置测试
    QCOMPARE(controlPositionCN(CONTROL_BRIDGE), QStringLiteral("驾驶台"));
    QCOMPARE(controlPositionCN(CONTROL_ECR), QStringLiteral("集控室"));
    QCOMPARE(controlPositionCN(CONTROL_LOCAL), QStringLiteral("机旁"));

    // 报警类型测试
    QCOMPARE(alarmTypeCN(ALARM_WARNING), QStringLiteral("警告"));
    QCOMPARE(alarmTypeCN(ALARM_SLOW_DOWN), QStringLiteral("故障降速"));
    QCOMPARE(alarmTypeCN(ALARM_SHUT_DOWN), QStringLiteral("故障停车"));

    // 主机命令测试
    QCOMPARE(engineCommandCN(CMD_START), QStringLiteral("起动"));
    QCOMPARE(engineCommandCN(CMD_STOP), QStringLiteral("停止"));
    QCOMPARE(engineCommandCN(CMD_ESTOP), QStringLiteral("紧急停车"));

    qDebug() << "[PASS] 工具函数测试通过";
}

void TestCanProtocol::testControlAuthority()
{
    ControlAuthorityManager authority;
    QCOMPARE(authority.currentPosition(), CONTROL_BRIDGE);
    QVERIFY(authority.isCommandSourceAuthorized(NODE_ACP));
    QVERIFY(authority.isCommandSourceAuthorized(NODE_LTU));
    QVERIFY(!authority.isCommandSourceAuthorized(NODE_MPP));

    CanMsgTransferReq force{};
    force.fromPosition = CONTROL_BRIDGE;
    force.toPosition = CONTROL_LOCAL;
    force.requestType = TRANSFER_FORCE;
    force.transactionId = 1;
    force.stateVersion = 1;
    force.flags = 1;

    QString error;
    QVERIFY(authority.applyTransfer(force, NODE_LCP, &error));
    QCOMPARE(authority.currentPosition(), CONTROL_LOCAL);
    QVERIFY(authority.isCommandSourceAuthorized(NODE_LCP));
    QVERIFY(!authority.isCommandSourceAuthorized(NODE_ACP));
    QVERIFY(authority.isEngineCommandAuthorized(NODE_ESU, CMD_ESTOP));

    force.transactionId = 2;
    force.stateVersion = 2;
    QVERIFY(!authority.applyTransfer(force, NODE_MPP, &error));
}

void TestCanProtocol::testCanRedundancyDedup()
{
    CanInterface canInterface(NODE_ACP);
    int delivered = 0;
    QObject::connect(&canInterface, &CanInterface::frameReceived,
                     [&delivered](const CanFrame &) { ++delivered; });

    CanMsgHeartbeat heartbeat{};
    heartbeat.nodeId = NODE_RPMU1;
    heartbeat.canAStatus = CAN_BUS_ACTIVE;
    heartbeat.canBStatus = CAN_BUS_ACTIVE;

    CanFrame frame;
    frame.from(heartbeat);
    frame.id = CanFrame::makeCanId(CAN_FUNC_HEARTBEAT, NODE_RPMU1,
                                    NODE_BROADCAST);

    canInterface.processIncomingFrame(frame, 0);
    QCOMPARE(delivered, 1);
    QVERIFY(canInterface.isNodeOnline(NODE_RPMU1));

    // 同一载荷从另一物理总线在 5 ms 内到达，只交付一次。
    canInterface.processIncomingFrame(frame, 1);
    QCOMPARE(delivered, 1);

    // 同一 ID 但有效载荷变化，必须作为新业务帧交付。
    heartbeat.uptime = 1;
    frame.from(heartbeat);
    canInterface.processIncomingFrame(frame, 1);
    QCOMPARE(delivered, 2);

    frame.dlc = 9;
    canInterface.processIncomingFrame(frame, 0);
    QCOMPARE(delivered, 2);
}
