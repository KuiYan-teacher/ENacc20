/*
 * @file esu_controller.cpp
 * @brief 安全单元控制器实现
 *
 * 主机安全单元DPU的核心控制器实现
 * 负责初始化各子系统、处理CAN消息、安全参数监测、报警发送
 */
#include "esu_controller.h"
#include "safety_logic.h"
#include "../io/safety_sensor.h"
#include "../config/esu_config.h"

#include <QDebug>
#include <QCoreApplication>

// ============================================================
// 构造/析构
// ============================================================

EsuController::EsuController(QObject *parent)
    : DpuBase(NODE_ESU, QStringLiteral("ESU"), parent)
    , m_safetyLogic(new SafetyLogic(this))
    , m_safetySensor(new SafetySensor(this))
    , m_config(new EsuConfig("esu_config.ini", this))
    , m_safetyCheckTimer(new QTimer(this))
{
}

EsuController::~EsuController()
{
    if (m_safetyCheckTimer->isActive()) {
        m_safetyCheckTimer->stop();
    }
}

// ============================================================
// 初始化
// ============================================================

bool EsuController::initialize()
{
    return initialize("esu_config.ini");
}

bool EsuController::initialize(const QString &configPath)
{
    qDebug() << "[ESU] 初始化主机安全单元 (NODE_ESU = 0x01)...";

    // 1. 加载配置
    m_config = new EsuConfig(configPath, this);
    if (!m_config->load()) {
        qWarning() << "[ESU] 配置加载失败, 使用默认值";
        m_config->setDefaults();
    }

    // 2. 初始化安全传感器
    if (!m_safetySensor->initialize()) {
        qWarning() << "[ESU] 安全传感器初始化失败";
    }

    // 3. 初始化安全逻辑
    m_safetyLogic->initialize(m_config);

    // 4. 连接内部信号
    connectInternalSignals();

    // 5. 初始化CAN接口
    if (m_canInterface) {
        qDebug() << "[ESU] CAN接口已就绪";
    } else {
        qDebug() << "[ESU] CAN接口未设置 (开发模式)";
    }

    // 6. 启动心跳定时器
    startHeartbeat(m_config->heartbeatInterval());

    // 7. 启动安全参数检查定时器
    m_safetyCheckTimer->start(m_config->safetyCheckInterval());

    // 8. 启动数据刷新定时器 (周期性发送状态)
    m_dataRefreshTimer->start(m_config->dataRefreshInterval());

    // 9. 设置节点状态为激活
    setNodeState(DPU_ACTIVE);

    qDebug() << "[ESU] 初始化完成:"
             << "节点ID=" << static_cast<int>(getNodeId())
             << "类型=" << m_config->nodeType()
             << "安全参数数=" << m_config->safetyParams().size()
             << "检查周期=" << m_config->safetyCheckInterval() << "ms";

    return true;
}

// ============================================================
// DpuBase 接口实现
// ============================================================

DpuNodeId EsuController::getNodeId() const
{
    return NODE_ESU;
}

void EsuController::processCanFrame(const CanFrame &frame)
{
    DpuNodeId srcNode = frame.sourceNode();
    DpuNodeId dstNode = frame.targetNode();
    CanFunctionType func = frame.funcType();

    // 只处理目标为本节点(ESU)或广播的消息
    if (dstNode != NODE_ESU && dstNode != NODE_BROADCAST) {
        return;
    }

    qDebug() << "[ESU] RX:" << frame.toString();

    switch (func) {
    case CAN_FUNC_RPM_DATA: {
        // 接收转速数据, 用于超速检测
        if (frame.dlc >= 4) {
            const CanMsgRpm &rpmMsg = frame.as<CanMsgRpm>();
            if (rpmMsg.status == 1) {
                // 更新超速检测
                m_safetyLogic->updateOverspeed(static_cast<int>(rpmMsg.currentRpm));
            }
        }
        break;
    }

    case CAN_FUNC_PRESSURE_DATA: {
        // 接收压力数据 (来自MEI)
        if (frame.dlc >= 4) {
            const CanMsgPressure &pressMsg = frame.as<CanMsgPressure>();
            // MEI发送的压力数据可用于辅助安全监测
            Q_UNUSED(pressMsg)
        }
        break;
    }

    case CAN_FUNC_COMMAND:
    case CAN_FUNC_ENGINE_CMD: {
        // 接收操作站命令；安全输出仍由 ESU 独立产生。
        if (frame.dlc >= 1) {
            uint8_t cmdType = frame.data[0];
            switch (static_cast<EngineCommandType>(cmdType)) {
            case CMD_CANCEL_SLOWDOWN:
                m_safetyLogic->cancelSlowDown();
                qDebug() << "[ESU] 收到取消降速命令";
                break;
            case CMD_CANCEL_SHUTDOWN:
                m_safetyLogic->cancelShutDown();
                qDebug() << "[ESU] 收到取消停车命令";
                break;
            case CMD_ESTOP:
                // 紧急停车: 直接触发停车
                m_safetyLogic->triggerEmergencyShutDown();
                sendAlarmData(0x01FF,
                              static_cast<uint8_t>(ALARM_SHUT_DOWN),
                              static_cast<uint8_t>(ALARM_ACTIVE), 0);
                qDebug() << "[ESU] 收到紧急停车命令";
                break;
            default:
                break;
            }
        }
        break;
    }

    case CAN_FUNC_HEARTBEAT: {
        // 心跳数据 (来自其他节点)
        qDebug() << "[ESU] 心跳来自" << dpuNodeName(srcNode);
        break;
    }

    case CAN_FUNC_STATUS_DATA: {
        // 其他节点状态数据
        break;
    }

    default:
        break;
    }
}

// ============================================================
// 定时器槽
// ============================================================

void EsuController::onDataRefresh()
{
    // 周期性发送本节点状态
    sendStatus();

    // 发送当前报警状态 (如果有激活的报警)
    auto alarms = m_safetyLogic->alarmEntries();
    for (auto it = alarms.constBegin(); it != alarms.constEnd(); ++it) {
        if (it->state == ALARM_ACTIVE) {
            sendAlarmData(static_cast<uint16_t>(it->config.id),
                          static_cast<uint8_t>(it->config.alarmType),
                          static_cast<uint8_t>(it->state),
                          it->config.cancellable ? 1 : 0);
        }
    }
}

void EsuController::onSafetyCheckTick()
{
    // 更新传感器数据
    m_safetySensor->updateSensorData();

    // 使用最新传感器数据检查所有安全参数
    SafetySensorData data = m_safetySensor->currentData();
    m_safetyLogic->updateFromSensorData(data);
}

// ============================================================
// 内部信号连接
// ============================================================

void EsuController::connectInternalSignals()
{
    // 安全参数检查定时器
    connect(m_safetyCheckTimer, &QTimer::timeout,
            this, &EsuController::onSafetyCheckTick);

    // 报警触发 -> 发送CAN报警数据
    connect(m_safetyLogic, &SafetyLogic::alarmTriggered,
            this, [this](SafetyParamId paramId, AlarmType alarmType, const QString &message) {
        Q_UNUSED(message)
        auto alarms = m_safetyLogic->alarmEntries();
        auto it = alarms.find(paramId);
        if (it != alarms.end()) {
            sendAlarmData(static_cast<uint16_t>(paramId),
                          static_cast<uint8_t>(alarmType),
                          static_cast<uint8_t>(ALARM_ACTIVE),
                          it->config.cancellable ? 1 : 0);
        }

        // 发出信号通知外部
        emit alarmTriggered(static_cast<uint16_t>(paramId),
                           static_cast<uint8_t>(alarmType), message);
    });

    // 降速命令 -> 发送到DGU/MEI
    connect(m_safetyLogic, &SafetyLogic::slowDownCommand,
            this, &EsuController::sendSlowDownCommand);

    // 停车命令 -> 发送到DGU/MEI
    connect(m_safetyLogic, &SafetyLogic::shutDownCommand,
            this, &EsuController::sendShutDownCommand);
}

// ============================================================
// CAN消息发送
// ============================================================

void EsuController::sendAlarmData(uint16_t alarmId, uint8_t alarmType,
                                    uint8_t alarmState, uint8_t cancellable)
{
    CanMsgAlarm alarmMsg;
    std::memset(&alarmMsg, 0, sizeof(alarmMsg));
    alarmMsg.alarmId = alarmId;
    alarmMsg.alarmType = alarmType;
    alarmMsg.alarmState = alarmState;
    alarmMsg.cancellable = cancellable;

    CanFrame frame;
    frame.from(alarmMsg);
    frame.id = CanFrame::makeCanId(CAN_FUNC_ALARM_DATA, NODE_ESU, NODE_BROADCAST);
    sendCanFrame(frame);

    qDebug() << "[ESU] 发送报警数据: ID=0x"
             << QString::number(alarmId, 16)
             << "类型=" << alarmTypeCN(static_cast<AlarmType>(alarmType))
             << "状态=" << alarmState;
}

void EsuController::sendSlowDownCommand(bool active)
{
    // 发送降速命令到DGU和MEI
    CanMsgEngineCmd cmd;
    std::memset(&cmd, 0, sizeof(cmd));
    cmd.commandType = active ? static_cast<uint8_t>(CMD_SLOW_DOWN) : static_cast<uint8_t>(CMD_CANCEL_SLOWDOWN);
    cmd.param1 = 1;  ///< 标记为安全降速

    CanFrame frame;
    frame.from(cmd);

    // 发送到DGU
    frame.id = CanFrame::makeCanId(CAN_FUNC_ENGINE_CMD, NODE_ESU, NODE_DGU);
    sendCanFrame(frame);

    // 发送到MEI
    frame.id = CanFrame::makeCanId(CAN_FUNC_ENGINE_CMD, NODE_ESU, NODE_MEI);
    sendCanFrame(frame);

    qDebug() << "[ESU]" << (active ? "发送降速命令" : "取消降速命令")
             << "到DGU/MEI";
}

void EsuController::sendShutDownCommand(bool active)
{
    // 发送停车命令到DGU和MEI
    CanMsgEngineCmd cmd;
    std::memset(&cmd, 0, sizeof(cmd));
    cmd.commandType = active ? static_cast<uint8_t>(CMD_ESTOP) : static_cast<uint8_t>(CMD_CANCEL_SHUTDOWN);
    cmd.param1 = 1;  ///< 标记为安全停车

    CanFrame frame;
    frame.from(cmd);

    // 发送到DGU
    frame.id = CanFrame::makeCanId(CAN_FUNC_ENGINE_CMD, NODE_ESU, NODE_DGU);
    sendCanFrame(frame);

    // 发送到MEI
    frame.id = CanFrame::makeCanId(CAN_FUNC_ENGINE_CMD, NODE_ESU, NODE_MEI);
    sendCanFrame(frame);

    qDebug() << "[ESU]" << (active ? "发送停车命令" : "取消停车命令")
             << "到DGU/MEI";
}
