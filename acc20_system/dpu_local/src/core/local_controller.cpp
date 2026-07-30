#include "local_controller.h"
#include "engine_data.h"
#include "local_config.h"
#include "can_protocol.h"

#ifndef ACC20_NO_CAN_HARDWARE
#include "can_interface.h"
#endif

#include <QDebug>
#include <cstring>

LocalController::LocalController(QObject *parent)
    : DpuBase(NODE_LCP, QStringLiteral("LCP"), parent)
    , m_dataModel(new EngineDataModel(this))
    , m_config(nullptr)
    , m_inLocalControl(false)
    , m_localSwitch(LOCAL_SWITCH_LOCAL)   // 机旁默认在Local位置
    , m_ecrSwitch(ECR_SWITCH_ECR)          // ECR开关默认在ECR位置
{
}

LocalController::~LocalController()
{
}

bool LocalController::initialize()
{
    return initialize("local_config.ini");
}

bool LocalController::initialize(const QString &configPath)
{
    qDebug() << "[LocalController] Initializing Local DPU...";

    // 1. 创建配置对象并加载
    m_config = new LocalConfig(configPath, this);
    m_config->load();
    m_dataModel->setMinRpmLimit(m_config->minStableRpm());
    m_dataModel->setMaxRpmLimit(m_config->maxRpm());

    // 2. 连接信号
    connectSignals();

    // 3. 设置初始状态
    m_dataModel->setSetpointRpm(0);
    m_dataModel->setLeverPosition(0);
    m_dataModel->setStartAirPressure(30);
    m_dataModel->setCurrentControl(CONTROL_LOCAL);

    SystemFlags flags = createEmptySystemFlags();
    flags.systemReady = true;
    flags.engineReady = true;
    flags.atSea = false;
    m_dataModel->setSystemFlags(flags);

    // 4. 启动数据刷新定时器
    m_dataRefreshTimer->start(50);

    // 5. 启动统一节点心跳（设计要求 100 ms）
    startHeartbeat(100);

    // 6. 机旁开关处于 LOCAL 时取得控制权
    m_inLocalControl = (m_localSwitch == LOCAL_SWITCH_LOCAL);
    setNodeState(DPU_ACTIVE);

    emit initialized(true);
    qDebug() << "[LocalController] Initialized successfully."
             << "Node: LOCAL (ID:" << m_config->nodeId() << ")"
             << "NODE_LCP(0x0C) — 最高控制优先级";
    return true;
}

void LocalController::connectSignals()
{
    // ===================== 数据刷新 =====================
    connect(m_dataRefreshTimer, &QTimer::timeout,
            this, [this]() {
        // 实际部署时从 CAN 总线周期读取数据
    });

}

// ============================================================
// 控制权管理
// ============================================================
void LocalController::forceTakeControl()
{
    qDebug() << "[LocalController] FORCE taking control — Local has highest priority";

    const ControlPosition previous = m_dataModel->currentControl();
    m_inLocalControl = true;
    m_dataModel->setCurrentControl(CONTROL_LOCAL);

    // 发送控制权强制切换 CAN 消息
    CanMsgTransferReq request{};
    request.fromPosition = static_cast<uint8_t>(previous);
    request.toPosition = static_cast<uint8_t>(CONTROL_LOCAL);
    request.requestType = TRANSFER_FORCE;
    request.flags = 0x01;
    sendCanMessage(CAN_FUNC_TRANSFER_REQ, NODE_BROADCAST,
                   encodeCanPayload(request));

    // 同时发送状态数据通知所有节点
    CanMsgStatus status{};
    status.nodeState = DPU_ACTIVE;
    sendCanMessage(CAN_FUNC_STATUS_DATA, NODE_BROADCAST,
                   encodeCanPayload(status));

    emit controlTaken();
    qDebug() << "[LocalController] Local control established";
}

void LocalController::yieldControlToEcr()
{
    if (!m_inLocalControl) {
        qDebug() << "[LocalController] Not in local control";
        return;
    }

    qDebug() << "[LocalController] Yielding control to ECR";

    m_inLocalControl = false;
    m_dataModel->setCurrentControl(CONTROL_ECR);

    // 发送控制权切换 CAN 消息
    CanMsgTransferReq request{};
    request.fromPosition = static_cast<uint8_t>(CONTROL_LOCAL);
    request.toPosition = static_cast<uint8_t>(CONTROL_ECR);
    request.requestType = TRANSFER_COMMIT;
    sendCanMessage(CAN_FUNC_TRANSFER_REQ, NODE_MPP,
                   encodeCanPayload(request));
}

void LocalController::yieldControlToBridge()
{
    if (!m_inLocalControl) {
        qDebug() << "[LocalController] Not in local control";
        return;
    }

    qDebug() << "[LocalController] Yielding control to Bridge";

    m_inLocalControl = false;
    m_dataModel->setCurrentControl(CONTROL_BRIDGE);

    // 发送控制权切换 CAN 消息
    CanMsgTransferReq request{};
    request.fromPosition = static_cast<uint8_t>(CONTROL_LOCAL);
    request.toPosition = static_cast<uint8_t>(CONTROL_BRIDGE);
    request.requestType = TRANSFER_COMMIT;
    sendCanMessage(CAN_FUNC_TRANSFER_REQ, NODE_ACP,
                   encodeCanPayload(request));
}

void LocalController::yieldControl()
{
    if (!m_inLocalControl) {
        qDebug() << "[LocalController] Not in local control - cannot yield";
        return;
    }

    // 根据ECR开关决定目标位置
    ControlPosition target = (m_ecrSwitch == ECR_SWITCH_BRIDGE)
                             ? CONTROL_BRIDGE : CONTROL_ECR;

    qDebug() << "[LocalController] Yielding control - target:"
             << controlPositionCN(target);

    m_inLocalControl = false;
    m_dataModel->setCurrentControl(target);

    // 发送控制权切换 CAN 消息
    CanMsgTransferReq request{};
    request.fromPosition = static_cast<uint8_t>(CONTROL_LOCAL);
    request.toPosition = static_cast<uint8_t>(target);
    request.requestType = TRANSFER_COMMIT;
    sendCanMessage(CAN_FUNC_TRANSFER_REQ, NODE_BROADCAST,
                   encodeCanPayload(request));
}

// ============================================================
// 转换开关操作
// ============================================================
void LocalController::setLocalSwitchPosition(LocalSwitchPosition pos)
{
    if (m_localSwitch == pos) return;

    qDebug() << "[LocalController] Local switch changed:"
             << localSwitchCN(m_localSwitch) << "->" << localSwitchCN(pos);

    m_localSwitch = pos;

    // 机旁开关切换到Local位置时，机旁自动取得控制权
    if (pos == LOCAL_SWITCH_LOCAL) {
        qDebug() << "[LocalController] Local switch to LOCAL - forcing control to Local";
        forceTakeControl();
    }
    // 机旁开关切换到Remote位置时，机旁放弃控制权
    else if (pos == LOCAL_SWITCH_REMOTE && m_inLocalControl) {
        qDebug() << "[LocalController] Local switch to REMOTE - yielding control";
        m_inLocalControl = false;

        // 根据ECR开关决定控制位置
        ControlPosition target = (m_ecrSwitch == ECR_SWITCH_BRIDGE)
                                 ? CONTROL_BRIDGE : CONTROL_ECR;
        m_dataModel->setCurrentControl(target);

        // 广播控制权切换
        CanMsgTransferReq request{};
        request.fromPosition = static_cast<uint8_t>(CONTROL_LOCAL);
        request.toPosition = static_cast<uint8_t>(target);
        request.requestType = TRANSFER_COMMIT;
        sendCanMessage(CAN_FUNC_TRANSFER_REQ, NODE_BROADCAST,
                       encodeCanPayload(request));
    }

    // 广播转换开关状态
    QByteArray switchData;
    switchData.resize(8);
    switchData.fill(0);
    switchData[0] = static_cast<uint8_t>(pos);
    switchData[1] = static_cast<uint8_t>(m_ecrSwitch);
    switchData[2] = static_cast<uint8_t>(m_dataModel->currentControl());
    sendCanMessage(CAN_FUNC_STATUS_DATA, NODE_BROADCAST, switchData);
}

void LocalController::setEcrSwitchPosition(EcrSwitchPosition pos)
{
    if (m_ecrSwitch == pos) return;

    qDebug() << "[LocalController] ECR switch changed:"
             << ecrSwitchCN(m_ecrSwitch) << "->" << ecrSwitchCN(pos);

    m_ecrSwitch = pos;

    // 如果机旁开关在Remote位置，ECR开关影响控制位置
    if (m_localSwitch == LOCAL_SWITCH_REMOTE && !m_inLocalControl) {
        ControlPosition target = (pos == ECR_SWITCH_BRIDGE)
                                 ? CONTROL_BRIDGE : CONTROL_ECR;
        if (m_dataModel->currentControl() != target) {
            qDebug() << "[LocalController] ECR switch change - updating control to"
                     << controlPositionCN(target);
            const ControlPosition previous = m_dataModel->currentControl();
            m_dataModel->setCurrentControl(target);

            // 广播控制权切换
            CanMsgTransferReq request{};
            request.fromPosition = static_cast<uint8_t>(previous);
            request.toPosition = static_cast<uint8_t>(target);
            request.requestType = TRANSFER_COMMIT;
            sendCanMessage(CAN_FUNC_TRANSFER_REQ, NODE_BROADCAST,
                           encodeCanPayload(request));
        }
    }

    // 广播转换开关状态
    QByteArray switchData;
    switchData.resize(8);
    switchData.fill(0);
    switchData[0] = static_cast<uint8_t>(m_localSwitch);
    switchData[1] = static_cast<uint8_t>(pos);
    switchData[2] = static_cast<uint8_t>(m_dataModel->currentControl());
    sendCanMessage(CAN_FUNC_STATUS_DATA, NODE_BROADCAST, switchData);
}

// ============================================================
// 直接主机控制
// ============================================================
void LocalController::directStart()
{
    if (!m_inLocalControl) {
        qDebug() << "[LocalController] Cannot start — not in local control";
        return;
    }

    auto flags = m_dataModel->systemFlags();
    if (flags.emergencyStop) {
        qDebug() << "[LocalController] Cannot start — emergency stop active";
        return;
    }

    qDebug() << "[LocalController] DIRECT START command";

    // 主机动作由 MEI 执行，使用类型明确的 ENGINE_CMD。
    sendEngineCommand(CMD_START);

    // 更新数据模型
    m_dataModel->setSetpointRpm(24); // 微速正车
    m_dataModel->setLeverPosition(24);
    m_dataModel->setCurrentGear(TG_DEAD_SLOW_AHEAD);

    emit startCommandSent();
}

void LocalController::directStop()
{
    if (!m_inLocalControl) {
        qDebug() << "[LocalController] Cannot stop — not in local control";
        return;
    }

    qDebug() << "[LocalController] DIRECT STOP command";

    sendEngineCommand(CMD_STOP);

    // 更新数据模型
    m_dataModel->setSetpointRpm(0);
    m_dataModel->setLeverPosition(0);
    m_dataModel->setCurrentGear(TG_STOP);

    emit stopCommandSent();
}

void LocalController::directAhead()
{
    if (!m_inLocalControl) {
        qDebug() << "[LocalController] Cannot reverse — not in local control";
        return;
    }

    qDebug() << "[LocalController] DIRECT AHEAD (forward) command";

    sendEngineCommand(CMD_REVERSE, 0, 1);

    // 更新数据模型
    m_dataModel->setSetpointRpm(24);
    m_dataModel->setLeverPosition(24);
    m_dataModel->setCurrentGear(TG_DEAD_SLOW_AHEAD);

    emit reverseCommandSent(1); // 1 = 正车
}

void LocalController::directAstern()
{
    if (!m_inLocalControl) {
        qDebug() << "[LocalController] Cannot reverse — not in local control";
        return;
    }

    qDebug() << "[LocalController] DIRECT ASTERN (reverse) command";

    sendEngineCommand(CMD_REVERSE, 0, 2);

    // 更新数据模型
    m_dataModel->setSetpointRpm(-24);
    m_dataModel->setLeverPosition(-24);
    m_dataModel->setCurrentGear(TG_DEAD_SLOW_ASTERN);

    emit reverseCommandSent(-1); // -1 = 倒车
}

// ============================================================
// 紧急操作
// ============================================================
void LocalController::emergencyStop()
{
    qDebug() << "[LocalController] EMERGENCY STOP — Immediate fuel cutoff!";

    SystemFlags flags = m_dataModel->systemFlags();
    flags.emergencyStop = true;
    m_dataModel->setSystemFlags(flags);
    m_dataModel->setSetpointRpm(0);
    m_dataModel->setCurrentGear(TG_STOP);

    // 紧停使用统一主机命令并广播，MEI/DGU 均可立即安全停机。
    sendEngineCommand(CMD_ESTOP, 0, 0, NODE_BROADCAST);

    // 同时发送报警
    CanMsgAlarm alarm{};
    alarm.alarmId = 0xFFFF;
    alarm.alarmType = ALARM_SHUT_DOWN;
    alarm.alarmState = 1;
    alarm.cancellable = 0;
    sendCanMessage(CAN_FUNC_ALARM_DATA, NODE_BROADCAST,
                   encodeCanPayload(alarm));

    emit emergencyStopActivated();
}

void LocalController::resetEmergencyStop()
{
    qDebug() << "[LocalController] Emergency stop RESET";

    SystemFlags flags = m_dataModel->systemFlags();
    flags.emergencyStop = false;
    m_dataModel->setSystemFlags(flags);

    // 紧急停车复位只清除本地操作请求；ESU 锁存必须由安全逻辑单独复位。

    emit emergencyStopReset();
}

// ============================================================
// 辅助功能
// ============================================================
void LocalController::acknowledgeAlarms()
{
    auto alarms = m_dataModel->allAlarms();
    for (const auto &alarm : alarms) {
        if (alarm.active && !alarm.acknowledged) {
            m_dataModel->acknowledgeAlarm(alarm.id);
        }
    }
    qDebug() << "[LocalController] All alarms acknowledged";
}

void LocalController::cancelSlowdown()
{
    SystemFlags flags = m_dataModel->systemFlags();
    if (flags.slowDownActive) {
        flags.slowDownActive = false;
        m_dataModel->setSystemFlags(flags);
        qDebug() << "[LocalController] Slow down cancelled";
    }
    sendEngineCommand(CMD_CANCEL_SLOWDOWN, 0, 0, NODE_ESU);
}

void LocalController::cancelShutdown()
{
    SystemFlags flags = m_dataModel->systemFlags();
    if (flags.shutDownActive) {
        flags.shutDownActive = false;
        m_dataModel->setSystemFlags(flags);
        qDebug() << "[LocalController] Shut down cancelled";
    }
    sendEngineCommand(CMD_CANCEL_SHUTDOWN, 0, 0, NODE_ESU);
}

// ============================================================
// CAN 消息处理
// ============================================================
#ifndef ACC20_NO_CAN_HARDWARE
void LocalController::onCanFrameReceived(const QCanBusFrame &frame)
{
    processCanMessage(frame.frameId(), frame.payload());
}
#endif

void LocalController::processCanMessage(quint32 id, const QByteArray &data)
{
    // 解析 CAN ID
    DpuNodeId srcNode = static_cast<DpuNodeId>((id >> 13) & 0xFF);
    DpuNodeId dstNode = static_cast<DpuNodeId>((id >> 5) & 0xFF);
    CanFunctionType func = static_cast<CanFunctionType>((id >> 21) & 0xFF);

    // 只处理目标为 LCP 或广播的消息
    if (dstNode != NODE_LCP && dstNode != NODE_BROADCAST) {
        return;
    }

    qDebug() << "[LOCAL CAN] RX: func=0x" << QString::number(func, 16)
             << " src=" << dpuNodeName(srcNode)
             << " dst=" << dpuNodeName(dstNode)
             << " len=" << data.size();

    switch (func) {
    case CAN_FUNC_RPM_DATA: {
        if (data.size() >= 8) {
            CanMsgRpm msg{};
            std::memcpy(&msg, data.constData(), sizeof(msg));
            if (msg.status == 1) {
                m_dataModel->setCurrentRpm(msg.currentRpm);
                m_dataModel->setSetpointRpm(msg.setpointRpm);
                qDebug() << "[LOCAL CAN] RPM: current=" << msg.currentRpm
                         << " setpoint=" << msg.setpointRpm;
            }
        }
        break;
    }

    case CAN_FUNC_PRESSURE_DATA: {
        if (data.size() >= 8) {
            CanMsgPressure msg{};
            std::memcpy(&msg, data.constData(), sizeof(msg));
            m_dataModel->setStartAirPressure(msg.startAirPressure);
            qDebug() << "[LOCAL CAN] Pressure: startAir=" << msg.startAirPressure << " bar";
        }
        break;
    }

    case CAN_FUNC_FUEL_DATA: {
        if (data.size() >= 8) {
            CanMsgFuel msg{};
            std::memcpy(&msg, data.constData(), sizeof(msg));
            m_dataModel->setFuelIndex(msg.fuelIndex);
            qDebug() << "[LOCAL CAN] Fuel: index=" << msg.fuelIndex << "%";
        }
        break;
    }

    case CAN_FUNC_ALARM_DATA: {
        if (data.size() >= 8) {
            CanMsgAlarm msg{};
            std::memcpy(&msg, data.constData(), sizeof(msg));
            AlarmType type = static_cast<AlarmType>(msg.alarmType);
            bool active = (msg.alarmState == 1);
            m_dataModel->updateAlarm(msg.alarmId, active);
            if (active && msg.alarmState == 1) {
                m_dataModel->addAlarm(msg.alarmId,
                                      QString("Alarm #%1").arg(msg.alarmId),
                                      type);
            }
            qDebug() << "[LOCAL CAN] Alarm: id=" << msg.alarmId
                     << " type=" << msg.alarmType << " state=" << msg.alarmState;
        }
        break;
    }

    case CAN_FUNC_STATUS_DATA: {
        if (data.size() >= 8) {
            CanMsgStatus msg{};
            std::memcpy(&msg, data.constData(), sizeof(msg));
            qDebug() << "[LOCAL CAN] Node status:" << dpuNodeName(srcNode)
                     << " state=" << static_cast<int>(msg.nodeState);
        }
        break;
    }

    case CAN_FUNC_HEARTBEAT: {
        if (data.size() >= 8) {
            CanMsgHeartbeat msg{};
            std::memcpy(&msg, data.constData(), sizeof(msg));
            qDebug() << "[LOCAL CAN] Heartbeat:" << dpuNodeName(srcNode)
                     << " CAN A=" << static_cast<int>(msg.canAStatus)
                     << " CAN B=" << static_cast<int>(msg.canBStatus);
        }
        break;
    }

    case CAN_FUNC_TRANSFER_REQ: {
        if (data.size() >= 8) {
            CanMsgTransferReq msg{};
            std::memcpy(&msg, data.constData(), sizeof(msg));
            ControlPosition from = static_cast<ControlPosition>(msg.fromPosition);
            ControlPosition to = static_cast<ControlPosition>(msg.toPosition);

            if (msg.requestType == 0) {
                // 请求
                qDebug() << "[LOCAL CAN] Control transfer request:"
                         << controlPositionCN(from) << "->" << controlPositionCN(to);

                // 机旁是最高优先级，可以无条件取得控制权
                if (to == CONTROL_LOCAL) {
                    qDebug() << "[LOCAL CAN] Control transfer to Local — auto-confirming (highest priority)";
                    ControlPosition prev = m_dataModel->currentControl();
                    m_inLocalControl = true;
                    m_localSwitch = LOCAL_SWITCH_LOCAL; // 同步开关状态
                    m_dataModel->setCurrentControl(CONTROL_LOCAL);
                    emit controlTaken();

                    // 广播控制权状态变化到所有节点
                    CanMsgTransferReq response{};
                    response.fromPosition = static_cast<uint8_t>(prev);
                    response.toPosition = static_cast<uint8_t>(CONTROL_LOCAL);
                    response.requestType = TRANSFER_ACCEPT;
                    sendCanMessage(CAN_FUNC_TRANSFER_REQ, NODE_BROADCAST,
                                   encodeCanPayload(response));
                }
                // 机旁放弃控制权到其他位置，需要检查开关状态
                else if (from == CONTROL_LOCAL && m_inLocalControl) {
                    // 机旁开关必须在Remote位置才能放弃控制权
                    if (m_localSwitch == LOCAL_SWITCH_REMOTE) {
                        qDebug() << "[LOCAL CAN] Yielding control to" << controlPositionCN(to);
                        m_inLocalControl = false;
                        m_dataModel->setCurrentControl(to);

                        // 广播确认
                        CanMsgTransferReq response{};
                        response.fromPosition = static_cast<uint8_t>(CONTROL_LOCAL);
                        response.toPosition = static_cast<uint8_t>(to);
                        response.requestType = TRANSFER_ACCEPT;
                        sendCanMessage(CAN_FUNC_TRANSFER_REQ, NODE_BROADCAST,
                                       encodeCanPayload(response));
                    } else {
                        qDebug() << "[LOCAL CAN] Cannot yield control - switch is in LOCAL position";
                        // 发送拒绝
                        sendTransferResponse(from, to, 2); // 2 = 拒绝
                    }
                }
            } else if (msg.requestType == TRANSFER_ACCEPT ||
                       msg.requestType == TRANSFER_COMMIT ||
                       msg.requestType == TRANSFER_FORCE) {
                // 确认
                qDebug() << "[LOCAL CAN] Control transfer confirmed:" << controlPositionCN(from)
                         << "->" << controlPositionCN(to);
                m_inLocalControl = (to == CONTROL_LOCAL);
                m_dataModel->setCurrentControl(to);
            } else if (msg.requestType == 2) {
                // 拒绝
                qDebug() << "[LOCAL CAN] Control transfer rejected";
            }
        }
        break;
    }

    default:
        break;
    }
}

void LocalController::handleCanFrame(const CanFrame &frame)
{
    processCanFrame(frame);
}

void LocalController::processCanFrame(const CanFrame &frame)
{
    if (frame.dlc > 8) {
        qWarning() << "[LOCAL CAN] Invalid DLC:" << frame.dlc;
        return;
    }
    QByteArray payload(reinterpret_cast<const char*>(frame.data), frame.dlc);
    processCanMessage(frame.id, payload);
}

void LocalController::sendCanMessage(CanFunctionType func, DpuNodeId dst, const QByteArray &data)
{
    qDebug() << "[LOCAL CAN] TX: func=0x" << QString::number(func, 16)
             << " src=LCP dst=" << dpuNodeName(dst)
             << " len=" << qMin(data.size(), 8);

    DpuBase::sendCanFrame(func, dst, data);
}

void LocalController::sendEngineCommand(EngineCommandType command, int targetRpm,
                                        uint8_t targetDirection, DpuNodeId dst)
{
    CanMsgEngineCmd commandMsg{};
    commandMsg.commandType = static_cast<uint8_t>(command);
    commandMsg.targetRpm = static_cast<int16_t>(targetRpm);
    commandMsg.targetDirection = targetDirection;

    CanFrame frame;
    frame.from(commandMsg);
    frame.id = CanFrame::makeCanId(CAN_FUNC_ENGINE_CMD, NODE_LCP, dst);
    DpuBase::sendCanFrame(frame);
}

void LocalController::sendTransferResponse(ControlPosition from, ControlPosition to, int responseType)
{
    CanMsgTransferReq request{};
    request.fromPosition = static_cast<uint8_t>(CONTROL_LOCAL);
    request.toPosition = static_cast<uint8_t>(to);
    request.requestType = static_cast<uint8_t>(responseType);
    
    // 确定目标节点
    DpuNodeId dstNode = NODE_BROADCAST;
    if (from == CONTROL_BRIDGE) {
        dstNode = NODE_ACP; // 驾驶台节点
    } else if (from == CONTROL_ECR) {
        dstNode = NODE_MPP; // 集控室节点
    }
    
    sendCanMessage(CAN_FUNC_TRANSFER_REQ, dstNode,
                   encodeCanPayload(request));
    
    qDebug() << "[LOCAL CAN] Transfer response: from=" << controlPositionCN(from)
             << " to=" << controlPositionCN(to)
             << " type=" << (responseType == 1 ? "confirm" : "reject");
}
