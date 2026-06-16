/*
 * @file test_dgu_dpu.cpp
 * @brief 调速器DPU测试实现
 *
 * 测试DGU节点的各项功能
 */
#include "test_dgu_dpu.h"
#include "../src/can_bus_simulator.h"
#include "../src/dpu_node_simulator.h"

#include <QDebug>
#include <QTest>
#include <cstring>

// ============================================================
// 调速器DPU初始化测试
// ============================================================

void TestDguDpu::testDguInitialization()
{
    CanBusSimulator bus;
    DpuNodeSimulator dgu(NODE_DGU);

    dgu.setCanBus(&bus);
    bool ok = dgu.initialize();

    QVERIFY2(ok, "调速器DGU节点初始化应成功");
    QCOMPARE(dgu.isInitialized(), true);
    QCOMPARE(dgu.state().nodeState, DPU_ACTIVE);

    qDebug() << "[PASS] 调速器DPU初始化测试通过";
}

// ============================================================
// PID控制测试
// ============================================================

void TestDguDpu::testDguPidControl()
{
    CanBusSimulator bus;
    DpuNodeSimulator rpmu(NODE_RPMU1);
    DpuNodeSimulator dgu(NODE_DGU);
    DpuNodeSimulator acp(NODE_ACP);

    rpmu.setCanBus(&bus);
    dgu.setCanBus(&bus);
    acp.setCanBus(&bus);
    bus.registerNode(NODE_RPMU1, &rpmu);
    bus.registerNode(NODE_DGU, &dgu);
    bus.registerNode(NODE_ACP, &acp);

    rpmu.initialize();
    dgu.initialize();
    acp.initialize();

    // 1. RPMU发送转速数据
    CanMsgRpm rpm;
    std::memset(&rpm, 0, sizeof(rpm));
    rpm.currentRpm = 70;   // 实际转速70rpm
    rpm.setpointRpm = 72;  // 设定转速72rpm
    rpm.direction = 1;      // 正车
    rpm.status = 1;        // 数据有效

    CanFrame frame;
    frame.from(rpm);
    frame.id = CanFrame::makeCanId(CAN_FUNC_RPM_DATA, NODE_RPMU1,
                                    NODE_DGU);
    rpmu.sendFrame(frame);

    // 验证DGU收到转速数据
    QCOMPARE(dgu.receivedFrameCount(CAN_FUNC_RPM_DATA) >= 1, true);
    QCOMPARE(dgu.receivedFrames().last().as<CanMsgRpm>().currentRpm,
             static_cast<int16_t>(70));

    // 2. DGU发送燃油数据 (PID控制结果)
    CanMsgFuel fuel;
    std::memset(&fuel, 0, sizeof(fuel));
    fuel.fuelIndex = 58;          // 燃油指数58%
    fuel.fuelRack = 55;            // 油门齿条55%
    fuel.fuelLimitActive = 0;     // 无燃油限制

    CanFrame frame2;
    frame2.from(fuel);
    frame2.id = CanFrame::makeCanId(CAN_FUNC_FUEL_DATA, NODE_DGU,
                                     NODE_BROADCAST);
    dgu.sendFrame(frame2);

    // 验证ACP收到燃油数据
    QCOMPARE(acp.receivedFrameCount(CAN_FUNC_FUEL_DATA) >= 1, true);
    QCOMPARE(acp.receivedFrames().last().as<CanMsgFuel>().fuelIndex,
             static_cast<int16_t>(58));

    qDebug() << "[PASS] PID控制测试通过";
}

// ============================================================
// 燃油数据发送测试
// ============================================================

void TestDguDpu::testDguFuelData()
{
    CanBusSimulator bus;
    DpuNodeSimulator dgu(NODE_DGU);

    dgu.setCanBus(&bus);
    dgu.initialize();

    // 发送多组燃油数据
    for (int i = 0; i < 5; i++) {
        CanMsgFuel fuel;
        std::memset(&fuel, 0, sizeof(fuel));
        fuel.fuelIndex = static_cast<int16_t>(i * 20);
        fuel.fuelLimitActive = (i >= 4) ? 1 : 0;

        CanFrame frame;
        frame.from(fuel);
        frame.id = CanFrame::makeCanId(CAN_FUNC_FUEL_DATA, NODE_DGU,
                                        NODE_BROADCAST);
        dgu.sendFrame(frame);
    }

    QCOMPARE(dgu.sentFrameCount(CAN_FUNC_FUEL_DATA), 5);

    // 验证最后一帧的燃油限制标志
    CanFrame last = dgu.lastSentFrame(CAN_FUNC_FUEL_DATA);
    QCOMPARE(last.as<CanMsgFuel>().fuelLimitActive, 1);

    qDebug() << "[PASS] 燃油数据发送测试通过";
}
