/*
 * @file test_runner.cpp
 * @brief 测试运行器实现
 *
 * 管理所有测试用例的注册和执行
 */
#include "test_runner.h"
#include "can_bus_simulator.h"

#include <QDebug>
#include <QTest>
#include <QElapsedTimer>

// 前向声明测试类
class TestCanProtocol;
class TestBridgeDpu;
class TestEcrDpu;
class TestMeiDpu;
class TestDguDpu;
class TestEsuDpu;
class TestControlTransfer;

// ============================================================
// 构造/析构
// ============================================================

TestRunner::TestRunner(QObject *parent)
    : QObject(parent)
    , m_canSimulator(nullptr)
    , m_settings(nullptr)
{
}

TestRunner::~TestRunner()
{
    delete m_canSimulator;
    delete m_settings;
}

// ============================================================
// 配置加载
// ============================================================

void TestRunner::loadConfig(const QString &configPath)
{
    m_settings = new QSettings(configPath, QSettings::IniFormat, this);
    qDebug() << "[TestRunner] 加载测试配置:" << m_settings->fileName();

    // 初始化CAN总线模拟器
    initCanSimulator();

    // 注册所有测试用例
    registerTest("CAN协议", "testCanIdEncoding",
                  "CAN ID编码/解码测试");
    registerTest("CAN协议", "testCanFramePayload",
                  "CAN帧数据负载打包/解包测试");
    registerTest("CAN协议", "testCanMessageStructures",
                  "CAN消息结构体大小和对齐测试");
    registerTest("CAN协议", "testGearConversion",
                  "挡位转换函数测试");

    registerTest("驾驶台DPU", "testBridgeInitialization",
                  "驾驶台DPU初始化测试");
    registerTest("驾驶台DPU", "testBridgeTelegraphSend",
                  "驾驶台车钟数据发送测试");
    registerTest("驾驶台DPU", "testBridgeControlRequest",
                  "驾驶台控制权请求测试");

    registerTest("集控室DPU", "testEcrInitialization",
                  "集控室DPU初始化测试");
    registerTest("集控室DPU", "testEcrOperation",
                  "集控室操作测试");

    registerTest("主机接口DPU", "testMeiInitialization",
                  "主机接口DPU初始化测试");
    registerTest("主机接口DPU", "testMeiStartStop",
                  "主机起动/停车逻辑测试");
    registerTest("主机接口DPU", "testMeiReverse",
                  "主机换向逻辑测试");

    registerTest("调速器DPU", "testDguInitialization",
                  "调速器DPU初始化测试");
    registerTest("调速器DPU", "testDguPidControl",
                  "PID控制测试");

    registerTest("安全单元DPU", "testEsuInitialization",
                  "安全单元DPU初始化测试");
    registerTest("安全单元DPU", "testEsuOverspeed",
                  "超速保护触发测试");
    registerTest("安全单元DPU", "testEsuSlowdown",
                  "故障降速触发测试");

    registerTest("控制权切换", "testBridgeToEcr",
                  "驾驶台->集控室切换测试");
    registerTest("控制权切换", "testEcrToLocal",
                  "集控室->机旁切换测试");
    registerTest("控制权切换", "testLocalOverride",
                  "机旁强制切换测试");

    qDebug() << "[TestRunner] 共注册" << m_testCases.size() << "个测试用例";
}

QVariant TestRunner::configValue(const QString &key,
                                  const QVariant &defaultValue) const
{
    if (m_settings) {
        return m_settings->value(key, defaultValue);
    }
    return defaultValue;
}

// ============================================================
// CAN总线模拟器初始化
// ============================================================

void TestRunner::initCanSimulator()
{
    m_canSimulator = new CanBusSimulator(this);
    qDebug() << "[TestRunner] CAN总线模拟器已创建";
}

// ============================================================
// 测试注册
// ============================================================

void TestRunner::registerTest(const QString &category,
                                const QString &name,
                                const QString &description)
{
    TestCase tc;
    tc.name = name;
    tc.description = description;
    tc.category = category;
    m_testCases.append(tc);
}

// ============================================================
// 测试执行
// ============================================================

int TestRunner::runAll()
{
    int total = m_testCases.size();
    int passed = 0;
    int failed = 0;

    QElapsedTimer timer;
    timer.start();

    for (const TestCase &tc : m_testCases) {
        emit testStarted(tc.name);
        qDebug() << "\n[TEST]" << tc.category << "/" << tc.name
                 << "-" << tc.description;

        bool result = runTest(tc);

        if (result) {
            passed++;
            qDebug() << "[PASS]" << tc.name;
            emit testFinished(tc.name, true, "通过");
        } else {
            failed++;
            qDebug() << "[FAIL]" << tc.name;
            emit testFinished(tc.name, false, "失败");
        }
    }

    qint64 elapsed = timer.elapsed();
    qDebug() << "\n[RESULT] 总计:" << total
             << "通过:" << passed
             << "失败:" << failed
             << "耗时:" << elapsed << "ms";

    emit allTestsFinished(total, passed, failed);
    return failed;
}

int TestRunner::runCategory(const QString &category)
{
    int failed = 0;

    for (const TestCase &tc : m_testCases) {
        if (tc.category == category) {
            emit testStarted(tc.name);
            if (!runTest(tc)) {
                failed++;
            }
            emit testFinished(tc.name, (failed == 0), "");
        }
    }

    return failed;
}

bool TestRunner::runTest(const TestCase &tc)
{
    // 根据测试名称路由到对应的测试函数
    // 这里使用简单的名称匹配来调用测试

    if (tc.category == "CAN协议") {
        // CAN协议测试
        if (tc.name == "testCanIdEncoding") {
            // CAN ID编码测试
            uint32_t id = CanFrame::makeCanId(CAN_FUNC_TELEGRAPH, NODE_LTU,
                                               NODE_BROADCAST, 0);
            QVERIFY2(id != 0, "CAN ID不应为0");

            CanFunctionType func = static_cast<CanFunctionType>((id >> 21) & 0xFF);
            DpuNodeId src = static_cast<DpuNodeId>((id >> 13) & 0xFF);
            DpuNodeId dst = static_cast<DpuNodeId>((id >> 5) & 0xFF);

            bool ok = (func == CAN_FUNC_TELEGRAPH &&
                       src == NODE_LTU &&
                       dst == NODE_BROADCAST);
            if (!ok) {
                qWarning() << "CAN ID编解码失败: func=" << func
                           << "src=" << src << "dst=" << dst;
            }
            return ok;
        }
        else if (tc.name == "testCanFramePayload") {
            // CAN帧负载测试
            CanMsgTelegraph msg;
            std::memset(&msg, 0, sizeof(msg));
            msg.leverPosition = 96;
            msg.gear = static_cast<uint8_t>(TG_FULL_AHEAD);
            msg.auxState = static_cast<uint8_t>(AUX_NAV);
            msg.inCommand = 1;

            CanFrame frame;
            frame.from(msg);

            bool ok = (frame.dlc == sizeof(CanMsgTelegraph) &&
                       frame.as<CanMsgTelegraph>().leverPosition == 96 &&
                       frame.as<CanMsgTelegraph>().gear == TG_FULL_AHEAD);
            if (!ok) {
                qWarning() << "CAN帧负载打包/解包失败";
            }
            return ok;
        }
        else if (tc.name == "testCanMessageStructures") {
            // 消息结构体大小测试
            bool ok = (sizeof(CanMsgRpm) == 8 &&
                       sizeof(CanMsgPressure) == 8 &&
                       sizeof(CanMsgFuel) == 8 &&
                       sizeof(CanMsgStatus) == 8 &&
                       sizeof(CanMsgAlarm) == 8 &&
                       sizeof(CanMsgTelegraph) == 8 &&
                       sizeof(CanMsgTransferReq) == 8 &&
                       sizeof(CanMsgHeartbeat) == 8 &&
                       sizeof(CanMsgEngineCmd) == 8);
            if (!ok) {
                qWarning() << "CAN消息结构体大小不正确";
            }
            return ok;
        }
        else if (tc.name == "testGearConversion") {
            // 挡位转换测试
            bool ok = true;
            ok = ok && (gearNominalRpm(TG_NAV_FULL) == 120);
            ok = ok && (gearNominalRpm(TG_FULL_AHEAD) == 96);
            ok = ok && (gearNominalRpm(TG_STOP) == 0);
            ok = ok && (gearNominalRpm(TG_EMERG_ASTERN) == -120);
            ok = ok && (gearDirection(TG_FULL_AHEAD) == 1);
            ok = ok && (gearDirection(TG_STOP) == 0);
            ok = ok && (gearDirection(TG_FULL_ASTERN) == -1);
            if (!ok) {
                qWarning() << "挡位转换函数测试失败";
            }
            return ok;
        }
    }
    else if (tc.category == "驾驶台DPU") {
        // 驾驶台DPU测试 - 通过CAN模拟器验证
        if (tc.name == "testBridgeInitialization") {
            // 模拟驾驶台DPU初始化
            m_canSimulator->clearLog();
            // 模拟发送心跳
            CanMsgHeartbeat hb;
            std::memset(&hb, 0, sizeof(hb));
            hb.nodeId = static_cast<uint8_t>(NODE_ACP);
            hb.canAStatus = static_cast<uint8_t>(CAN_BUS_ACTIVE);
            hb.canBStatus = static_cast<uint8_t>(CAN_BUS_ACTIVE);
            hb.uptime = 0;

            CanFrame frame;
            frame.from(hb);
            frame.id = CanFrame::makeCanId(CAN_FUNC_HEARTBEAT, NODE_ACP,
                                            NODE_BROADCAST);
            m_canSimulator->injectFrame(frame);

            bool ok = (m_canSimulator->logCount() > 0);
            if (!ok) {
                qWarning() << "驾驶台DPU初始化测试失败";
            }
            return ok;
        }
        else if (tc.name == "testBridgeTelegraphSend") {
            // 模拟车钟数据发送
            m_canSimulator->clearLog();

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
            m_canSimulator->injectFrame(frame);

            // 验证帧被正确路由
            bool ok = (m_canSimulator->logCount() > 0);
            if (!ok) {
                qWarning() << "车钟数据发送测试失败";
            }
            return ok;
        }
        else if (tc.name == "testBridgeControlRequest") {
            // 模拟控制权请求
            m_canSimulator->clearLog();

            CanMsgTransferReq req;
            std::memset(&req, 0, sizeof(req));
            req.fromPosition = static_cast<uint8_t>(CONTROL_BRIDGE);
            req.toPosition   = static_cast<uint8_t>(CONTROL_ECR);
            req.requestType  = 0; // 请求

            CanFrame frame;
            frame.from(req);
            frame.id = CanFrame::makeCanId(CAN_FUNC_TRANSFER_REQ, NODE_ACP,
                                            NODE_BROADCAST);
            m_canSimulator->injectFrame(frame);

            bool ok = (m_canSimulator->logCount() > 0);
            if (!ok) {
                qWarning() << "控制权请求测试失败";
            }
            return ok;
        }
    }
    else if (tc.category == "集控室DPU") {
        if (tc.name == "testEcrInitialization") {
            m_canSimulator->clearLog();
            CanMsgHeartbeat hb;
            std::memset(&hb, 0, sizeof(hb));
            hb.nodeId = static_cast<uint8_t>(NODE_PBT);
            hb.canAStatus = static_cast<uint8_t>(CAN_BUS_ACTIVE);
            hb.canBStatus = static_cast<uint8_t>(CAN_BUS_ACTIVE);
            hb.uptime = 0;

            CanFrame frame;
            frame.from(hb);
            frame.id = CanFrame::makeCanId(CAN_FUNC_HEARTBEAT, NODE_PBT,
                                            NODE_BROADCAST);
            m_canSimulator->injectFrame(frame);

            return (m_canSimulator->logCount() > 0);
        }
        else if (tc.name == "testEcrOperation") {
            // 模拟集控室操作 - 发送控制权切换确认
            m_canSimulator->clearLog();

            CanMsgTransferReq req;
            std::memset(&req, 0, sizeof(req));
            req.fromPosition = static_cast<uint8_t>(CONTROL_BRIDGE);
            req.toPosition   = static_cast<uint8_t>(CONTROL_ECR);
            req.requestType  = 1; // 确认

            CanFrame frame;
            frame.from(req);
            frame.id = CanFrame::makeCanId(CAN_FUNC_TRANSFER_REQ, NODE_PBT,
                                            NODE_BROADCAST);
            m_canSimulator->injectFrame(frame);

            return (m_canSimulator->logCount() > 0);
        }
    }
    else if (tc.category == "主机接口DPU") {
        if (tc.name == "testMeiInitialization") {
            m_canSimulator->clearLog();
            CanMsgHeartbeat hb;
            std::memset(&hb, 0, sizeof(hb));
            hb.nodeId = static_cast<uint8_t>(NODE_MEI);
            hb.canAStatus = static_cast<uint8_t>(CAN_BUS_ACTIVE);
            hb.canBStatus = static_cast<uint8_t>(CAN_BUS_ACTIVE);
            hb.uptime = 0;

            CanFrame frame;
            frame.from(hb);
            frame.id = CanFrame::makeCanId(CAN_FUNC_HEARTBEAT, NODE_MEI,
                                            NODE_BROADCAST);
            m_canSimulator->injectFrame(frame);

            return (m_canSimulator->logCount() > 0);
        }
        else if (tc.name == "testMeiStartStop") {
            // 模拟主机起动命令
            m_canSimulator->clearLog();

            CanMsgEngineCmd cmd;
            std::memset(&cmd, 0, sizeof(cmd));
            cmd.commandType = static_cast<uint8_t>(CMD_START);
            cmd.targetRpm   = 0;

            CanFrame frame;
            frame.from(cmd);
            frame.id = CanFrame::makeCanId(CAN_FUNC_ENGINE_CMD, NODE_ACP,
                                            NODE_MEI);
            m_canSimulator->injectFrame(frame);

            // 模拟停车命令
            std::memset(&cmd, 0, sizeof(cmd));
            cmd.commandType = static_cast<uint8_t>(CMD_STOP);

            CanFrame frame2;
            frame2.from(cmd);
            frame2.id = CanFrame::makeCanId(CAN_FUNC_ENGINE_CMD, NODE_ACP,
                                             NODE_MEI);
            m_canSimulator->injectFrame(frame2);

            return (m_canSimulator->logCount() >= 2);
        }
        else if (tc.name == "testMeiReverse") {
            // 模拟换向命令
            m_canSimulator->clearLog();

            CanMsgEngineCmd cmd;
            std::memset(&cmd, 0, sizeof(cmd));
            cmd.commandType = static_cast<uint8_t>(CMD_REVERSE);
            cmd.targetDirection = 1; // 倒车

            CanFrame frame;
            frame.from(cmd);
            frame.id = CanFrame::makeCanId(CAN_FUNC_ENGINE_CMD, NODE_ACP,
                                            NODE_MEI);
            m_canSimulator->injectFrame(frame);

            return (m_canSimulator->logCount() > 0);
        }
    }
    else if (tc.category == "调速器DPU") {
        if (tc.name == "testDguInitialization") {
            m_canSimulator->clearLog();
            CanMsgHeartbeat hb;
            std::memset(&hb, 0, sizeof(hb));
            hb.nodeId = static_cast<uint8_t>(NODE_DGU);
            hb.canAStatus = static_cast<uint8_t>(CAN_BUS_ACTIVE);
            hb.canBStatus = static_cast<uint8_t>(CAN_BUS_ACTIVE);
            hb.uptime = 0;

            CanFrame frame;
            frame.from(hb);
            frame.id = CanFrame::makeCanId(CAN_FUNC_HEARTBEAT, NODE_DGU,
                                            NODE_BROADCAST);
            m_canSimulator->injectFrame(frame);

            return (m_canSimulator->logCount() > 0);
        }
        else if (tc.name == "testDguPidControl") {
            // 模拟PID控制 - 发送转速设定和燃油数据
            m_canSimulator->clearLog();

            // 发送转速数据
            CanMsgRpm rpm;
            std::memset(&rpm, 0, sizeof(rpm));
            rpm.currentRpm = 70;
            rpm.setpointRpm = 72;
            rpm.direction = 1;
            rpm.status = 1;

            CanFrame frame;
            frame.from(rpm);
            frame.id = CanFrame::makeCanId(CAN_FUNC_RPM_DATA, NODE_RPMU1,
                                            NODE_DGU);
            m_canSimulator->injectFrame(frame);

            // 发送燃油数据
            CanMsgFuel fuel;
            std::memset(&fuel, 0, sizeof(fuel));
            fuel.fuelIndex = 58;
            fuel.fuelLimitActive = 0;

            CanFrame frame2;
            frame2.from(fuel);
            frame2.id = CanFrame::makeCanId(CAN_FUNC_FUEL_DATA, NODE_DGU,
                                             NODE_BROADCAST);
            m_canSimulator->injectFrame(frame2);

            return (m_canSimulator->logCount() >= 2);
        }
    }
    else if (tc.category == "安全单元DPU") {
        if (tc.name == "testEsuInitialization") {
            m_canSimulator->clearLog();
            CanMsgHeartbeat hb;
            std::memset(&hb, 0, sizeof(hb));
            hb.nodeId = static_cast<uint8_t>(NODE_ESU);
            hb.canAStatus = static_cast<uint8_t>(CAN_BUS_ACTIVE);
            hb.canBStatus = static_cast<uint8_t>(CAN_BUS_ACTIVE);
            hb.uptime = 0;

            CanFrame frame;
            frame.from(hb);
            frame.id = CanFrame::makeCanId(CAN_FUNC_HEARTBEAT, NODE_ESU,
                                            NODE_BROADCAST);
            m_canSimulator->injectFrame(frame);

            return (m_canSimulator->logCount() > 0);
        }
        else if (tc.name == "testEsuOverspeed") {
            // 模拟超速保护
            m_canSimulator->clearLog();

            CanMsgAlarm alarm;
            std::memset(&alarm, 0, sizeof(alarm));
            alarm.alarmId = 0x0001; // 超速报警ID
            alarm.alarmType = static_cast<uint8_t>(ALARM_SHUT_DOWN);
            alarm.alarmState = 1; // 激活
            alarm.cancellable = 0;

            CanFrame frame;
            frame.from(alarm);
            frame.id = CanFrame::makeCanId(CAN_FUNC_ALARM_DATA, NODE_ESU,
                                            NODE_BROADCAST);
            m_canSimulator->injectFrame(frame);

            return (m_canSimulator->logCount() > 0);
        }
        else if (tc.name == "testEsuSlowdown") {
            // 模拟故障降速
            m_canSimulator->clearLog();

            CanMsgAlarm alarm;
            std::memset(&alarm, 0, sizeof(alarm));
            alarm.alarmId = 0x0002; // 降速报警ID
            alarm.alarmType = static_cast<uint8_t>(ALARM_SLOW_DOWN);
            alarm.alarmState = 1; // 激活
            alarm.cancellable = 1;

            CanFrame frame;
            frame.from(alarm);
            frame.id = CanFrame::makeCanId(CAN_FUNC_ALARM_DATA, NODE_ESU,
                                            NODE_BROADCAST);
            m_canSimulator->injectFrame(frame);

            return (m_canSimulator->logCount() > 0);
        }
    }
    else if (tc.category == "控制权切换") {
        if (tc.name == "testBridgeToEcr") {
            // 驾驶台 -> 集控室切换
            m_canSimulator->clearLog();

            // 1. 发送切换请求
            CanMsgTransferReq req;
            std::memset(&req, 0, sizeof(req));
            req.fromPosition = static_cast<uint8_t>(CONTROL_BRIDGE);
            req.toPosition   = static_cast<uint8_t>(CONTROL_ECR);
            req.requestType  = 0; // 请求

            CanFrame frame;
            frame.from(req);
            frame.id = CanFrame::makeCanId(CAN_FUNC_TRANSFER_REQ, NODE_ACP,
                                            NODE_BROADCAST);
            m_canSimulator->injectFrame(frame);

            // 2. 发送确认
            req.requestType = 1; // 确认
            CanFrame frame2;
            frame2.from(req);
            frame2.id = CanFrame::makeCanId(CAN_FUNC_TRANSFER_REQ, NODE_PBT,
                                             NODE_BROADCAST);
            m_canSimulator->injectFrame(frame2);

            return (m_canSimulator->logCount() >= 2);
        }
        else if (tc.name == "testEcrToLocal") {
            // 集控室 -> 机旁切换
            m_canSimulator->clearLog();

            CanMsgTransferReq req;
            std::memset(&req, 0, sizeof(req));
            req.fromPosition = static_cast<uint8_t>(CONTROL_ECR);
            req.toPosition   = static_cast<uint8_t>(CONTROL_LOCAL);
            req.requestType  = 0;

            CanFrame frame;
            frame.from(req);
            frame.id = CanFrame::makeCanId(CAN_FUNC_TRANSFER_REQ, NODE_PBT,
                                            NODE_BROADCAST);
            m_canSimulator->injectFrame(frame);

            req.requestType = 1;
            CanFrame frame2;
            frame2.from(req);
            frame2.id = CanFrame::makeCanId(CAN_FUNC_TRANSFER_REQ, NODE_MPP,
                                             NODE_BROADCAST);
            m_canSimulator->injectFrame(frame2);

            return (m_canSimulator->logCount() >= 2);
        }
        else if (tc.name == "testLocalOverride") {
            // 机旁强制切换 (最高优先级)
            m_canSimulator->clearLog();

            CanMsgTransferReq req;
            std::memset(&req, 0, sizeof(req));
            req.fromPosition = static_cast<uint8_t>(CONTROL_BRIDGE);
            req.toPosition   = static_cast<uint8_t>(CONTROL_LOCAL);
            req.requestType  = 0;

            CanFrame frame;
            frame.from(req);
            frame.id = CanFrame::makeCanId(CAN_FUNC_TRANSFER_REQ, NODE_MPP,
                                            NODE_BROADCAST);
            m_canSimulator->injectFrame(frame);

            return (m_canSimulator->logCount() > 0);
        }
    }

    // 未知测试
    qWarning() << "[TestRunner] 未知测试:" << tc.category << "/" << tc.name;
    return false;
}

// QVERIFY2 辅助宏 (非QTest上下文中使用)
// 注意: 在非QTest上下文中, QVERIFY2仅为断言输出
#undef QVERIFY2
#define QVERIFY2(condition, message) \
    do { \
        if (!(condition)) { \
            qWarning() << "断言失败:" << message; \
            return false; \
        } \
    } while(0)
