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
    : QObject(parent)
    , m_dataModel(new EngineDataModel(this))
    , m_config(nullptr)
    , m_dataRefreshTimer(new QTimer(this))
    , m_heartbeatTimer(new QTimer(this))
    , m_inLocalControl(false)
    , m_localSwitch(LOCAL_SWITCH_LOCAL)   // 机旁默认在Local位置
    , m_ecrSwitch(ECR_SWITCH_ECR)          // ECR开关默认在ECR位置
{
}

LocalController::~LocalController()
{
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

    // 5. 启动心跳定时器
    m_heartbeatTimer->start(1000);

    // 6. 机旁默认具有控制权
    m_inLocalControl = true;

    emit initialized(true);
    qDebug() << "[LocalController] Initialized successfully."
             << "Node: LOCAL (ID:" << m_config->nodeId() << ")"
             << "NODE_MEI(0x05) — 最高控制优先级";
    return true;
}

void LocalController::connectSignals()
{
    // ===================== 数据刷新 =====================
    connect(m_dataRefreshTimer, &QTimer::timeout,
            this, [this]() {
        // 实际部署时从 CAN 总线周期读取数据
    });

    // ===================== 心跳发送 =====================
    connect(m_heartbeatTimer, &QTimer::timeout,
            this, [this]() {
        // 发送 MEI 节点心跳
        QByteArray heartbeatData;
        heartbeatData.resize(8);
        heartbeatData.fill(0);
        CanMsgHeartbeat *hb = reinterpret_cast<CanMsgHeartbeat*>(heartbeatData.data());
        hb->nodeId = NODE_MEI;
        hb->canAStatus = 0;
        hb->canBStatus = 0;
        hb->uptime = 0;
        sendCanMessage(CAN_FUNC_HEARTBEAT, NODE_BROADCAST, heartbeatData);
    });
}

// ============================================================
// 控制权管理
// ============================================================
void LocalController::forceTakeControl()
{
    qDebug() << "[LocalController] FORCE taking control — Local has highest priority";

    m_inLocalControl = true;
    m_dataModel->setCurrentControl(CONTROL_LOCAL);

    // 发送控制权强制切换 CAN 消息
    QByteArray data;
    data.resize(8);
    data.fill(0);
    CanMsgTransferReq *req = reinterpret_cast<CanMsgTransferReq*>(data.data());
    req->fromPosition = static_cast<uint8_t>(m_dataModel->currentControl());
    req->toPosition = static_cast<uint8_t>(CONTROL_LOCAL);
    req->requestType = 0; // 请求（机旁请求不需要确认）

    sendCanMessage(CAN_FUNC_TRANSFER_REQ, NODE_BROADCAST, data);

    // 同时发送状态数据通知所有节点
    QByteArray statusData;
    statusData.resize(8);
    statusData.fill(0);
    CanMsgStatus *status = reinterpret_cast<CanMsgStatus*>(statusData.data());
    status->nodeState = DPU_ACTIVE;
    sendCanMessage(CAN_FUNC_STATUS_DATA, NODE_BROADCAST, statusData);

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
    QByteArray data;
    data.resize(8);
    data.fill(0);
    CanMsgTransferReq *req = reinterpret_cast<CanMsgTransferReq*>(data.data());
    req->fromPosition = static_cast<uint8_t>(CONTROL_LOCAL);
    req->toPosition = static_cast<uint8_t>(CONTROL_ECR);
    req->requestType = 1; // 确认

    sendCanMessage(CAN_FUNC_TRANSFER_REQ, NODE_MPP, data);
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
    QByteArray data;
    data.resize(8);
    data.fill(0);
    CanMsgTransferReq *req = reinterpret_cast<CanMsgTransferReq*>(data.data());
    req->fromPosition = static_cast<uint8_t>(CONTROL_LOCAL);
    req->toPosition = static_cast<uint8_t>(CONTROL_BRIDGE);
    req->requestType = 1; // 确认

    sendCanMessage(CAN_FUNC_TRANSFER_REQ, NODE_ACP, data);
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
        QByteArray data;
        data.resize(8);
        data.fill(0);
        CanMsgTransferReq *req = reinterpret_cast<CanMsgTransferReq*>(data.data());
        req->fromPosition = static_cast<uint8_t>(CONTROL_LOCAL);
        req->toPosition = static_cast<uint8_t>(target);
        req->requestType = 1; // 确认
        sendCanMessage(CAN_FUNC_TRANSFER_REQ, NODE_BROADCAST, data);
    }

    // 广播转换开关状态
    QByteArray switchData;
    switchData.resize(8);
    switchData.fill(0);
    switchData[0] = static_cast<uint8_t>(pos);
    switchData[1] = static_cast<uint8_t>(m_ecrSwitch);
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
            m_dataModel->setCurrentControl(target);

            // 广播控制权切换
            QByteArray data;
            data.resize(8);
            data.fill(0);
            CanMsgTransferReq *req = reinterpret_cast<CanMsgTransferReq*>(data.data());
            req->fromPosition = static_cast<uint8_t>(m_dataModel->currentControl());
            req->toPosition = static_cast<uint8_t>(target);
            req->requestType = 1; // 确认
            sendCanMessage(CAN_FUNC_TRANSFER_REQ, NODE_BROADCAST, data);
        }
    }

    // 广播转换开关状态
    QByteArray switchData;
    switchData.resize(8);
    switchData.fill(0);
    switchData[0] = static_cast<uint8_t>(m_localSwitch);
    switchData[1] = static_cast<uint8_t>(pos);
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

    // 发送起动命令 CAN 消息到 DGU
    QByteArray data;
    data.resize(8);
    data.fill(0);
    // 命令字节: 0x01 = 起动
    data[0] = 0x01;
    sendCanMessage(CAN_FUNC_COMMAND, NODE_DGU, data);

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

    // 发送停车命令 CAN 消息到 DGU
    QByteArray data;
    data.resize(8);
    data.fill(0);
    data[0] = 0x02; // 停车
    sendCanMessage(CAN_FUNC_COMMAND, NODE_DGU, data);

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

    // 发送正车命令 CAN 消息
    QByteArray data;
    data.resize(8);
    data.fill(0);
    data[0] = 0x03; // 正车
    sendCanMessage(CAN_FUNC_COMMAND, NODE_DGU, data);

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

    // 发送倒车命令 CAN 消息
    QByteArray data;
    data.resize(8);
    data.fill(0);
    data[0] = 0x04; // 倒车
    sendCanMessage(CAN_FUNC_COMMAND, NODE_DGU, data);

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

    // 发送紧急停车 CAN 命令（广播到所有节点）
    QByteArray data;
    data.resize(8);
    data.fill(0);
    data[0] = 0xFF; // 紧急停车标志
    sendCanMessage(CAN_FUNC_COMMAND, NODE_BROADCAST, data);

    // 同时发送报警
    QByteArray alarmData;
    alarmData.resize(8);
    alarmData.fill(0);
    CanMsgAlarm *alarm = reinterpret_cast<CanMsgAlarm*>(alarmData.data());
    alarm->alarmId = 0xFFFF; // 紧急停车专用ID
    alarm->alarmType = 2;    // SHUT_DOWN
    alarm->alarmState = 1;  // Active
    alarm->cancellable = 0;  // 不可取消
    sendCanMessage(CAN_FUNC_ALARM_DATA, NODE_BROADCAST, alarmData);

    emit emergencyStopActivated();
}

void LocalController::resetEmergencyStop()
{
    qDebug() << "[LocalController] Emergency stop RESET";

    SystemFlags flags = m_dataModel->systemFlags();
    flags.emergencyStop = false;
    m_dataModel->setSystemFlags(flags);

    // 发送复位命令
    QByteArray data;
    data.resize(8);
    data.fill(0);
    data[0] = 0xFE; // 复位紧急停车
    sendCanMessage(CAN_FUNC_COMMAND, NODE_BROADCAST, data);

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
}

void LocalController::cancelShutdown()
{
    SystemFlags flags = m_dataModel->systemFlags();
    if (flags.shutDownActive) {
        flags.shutDownActive = false;
        m_dataModel->setSystemFlags(flags);
        qDebug() << "[LocalController] Shut down cancelled";
    }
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

    // 只处理目标为 MEI 或广播的消息
    if (dstNode != NODE_MEI && dstNode != NODE_BROADCAST) {
        return;
    }

    qDebug() << "[LOCAL CAN] RX: func=0x" << QString::number(func, 16)
             << " src=" << dpuNodeName(srcNode)
             << " dst=" << dpuNodeName(dstNode)
             << " len=" << data.size();

    switch (func) {
    case CAN_FUNC_RPM_DATA: {
        if (data.size() >= 8) {
            const CanMsgRpm *msg = reinterpret_cast<const CanMsgRpm*>(data.constData());
            if (msg->status == 1) {
                m_dataModel->setCurrentRpm(msg->currentRpm);
                m_dataModel->setSetpointRpm(msg->setpointRpm);
                qDebug() << "[LOCAL CAN] RPM: current=" << msg->currentRpm
                         << " setpoint=" << msg->setpointRpm;
            }
        }
        break;
    }

    case CAN_FUNC_PRESSURE_DATA: {
        if (data.size() >= 8) {
            const CanMsgPressure *msg = reinterpret_cast<const CanMsgPressure*>(data.constData());
            m_dataModel->setStartAirPressure(msg->startAirPressure);
            qDebug() << "[LOCAL CAN] Pressure: startAir=" << msg->startAirPressure << " bar";
        }
        break;
    }

    case CAN_FUNC_FUEL_DATA: {
        if (data.size() >= 8) {
            const CanMsgFuel *msg = reinterpret_cast<const CanMsgFuel*>(data.constData());
            m_dataModel->setFuelIndex(msg->fuelIndex);
            qDebug() << "[LOCAL CAN] Fuel: index=" << msg->fuelIndex << "%";
        }
        break;
    }

    case CAN_FUNC_ALARM_DATA: {
        if (data.size() >= 8) {
            const CanMsgAlarm *msg = reinterpret_cast<const CanMsgAlarm*>(data.constData());
            AlarmType type = static_cast<AlarmType>(msg->alarmType);
            bool active = (msg->alarmState == 1);
            m_dataModel->updateAlarm(msg->alarmId, active);
            if (active && msg->alarmState == 1) {
                m_dataModel->addAlarm(msg->alarmId,
                                      QString("Alarm #%1").arg(msg->alarmId),
                                      type);
            }
            qDebug() << "[LOCAL CAN] Alarm: id=" << msg->alarmId
                     << " type=" << msg->alarmType << " state=" << msg->alarmState;
        }
        break;
    }

    case CAN_FUNC_STATUS_DATA: {
        if (data.size() >= 8) {
            const CanMsgStatus *msg = reinterpret_cast<const CanMsgStatus*>(data.constData());
            qDebug() << "[LOCAL CAN] Node status:" << dpuNodeName(srcNode)
                     << " state=" << static_cast<int>(msg->nodeState);
        }
        break;
    }

    case CAN_FUNC_HEARTBEAT: {
        if (data.size() >= 8) {
            const CanMsgHeartbeat *msg = reinterpret_cast<const CanMsgHeartbeat*>(data.constData());
            qDebug() << "[LOCAL CAN] Heartbeat:" << dpuNodeName(srcNode)
                     << " CAN A=" << static_cast<int>(msg->canAStatus)
                     << " CAN B=" << static_cast<int>(msg->canBStatus);
        }
        break;
    }

    case CAN_FUNC_TRANSFER_REQ: {
        if (data.size() >= 8) {
            const CanMsgTransferReq *msg = reinterpret_cast<const CanMsgTransferReq*>(data.constData());
            ControlPosition from = static_cast<ControlPosition>(msg->fromPosition);
            ControlPosition to = static_cast<ControlPosition>(msg->toPosition);

            if (msg->requestType == 0) {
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
                    QByteArray respData;
                    respData.resize(8);
                    respData.fill(0);
                    CanMsgTransferReq *resp = reinterpret_cast<CanMsgTransferReq*>(respData.data());
                    resp->fromPosition = static_cast<uint8_t>(prev);
                    resp->toPosition = static_cast<uint8_t>(CONTROL_LOCAL);
                    resp->requestType = 1; // 确认
                    sendCanMessage(CAN_FUNC_TRANSFER_REQ, NODE_BROADCAST, respData);
                }
                // 机旁放弃控制权到其他位置，需要检查开关状态
                else if (from == CONTROL_LOCAL && m_inLocalControl) {
                    // 机旁开关必须在Remote位置才能放弃控制权
                    if (m_localSwitch == LOCAL_SWITCH_REMOTE) {
                        qDebug() << "[LOCAL CAN] Yielding control to" << controlPositionCN(to);
                        m_inLocalControl = false;
                        m_dataModel->setCurrentControl(to);

                        // 广播确认
                        QByteArray respData;
                        respData.resize(8);
                        respData.fill(0);
                        CanMsgTransferReq *resp = reinterpret_cast<CanMsgTransferReq*>(respData.data());
                        resp->fromPosition = static_cast<uint8_t>(CONTROL_LOCAL);
                        resp->toPosition = static_cast<uint8_t>(to);
                        resp->requestType = 1; // 确认
                        sendCanMessage(CAN_FUNC_TRANSFER_REQ, NODE_BROADCAST, respData);
                    } else {
                        qDebug() << "[LOCAL CAN] Cannot yield control - switch is in LOCAL position";
                        // 发送拒绝
                        sendTransferResponse(from, to, 2); // 2 = 拒绝
                    }
                }
            } else if (msg->requestType == 1) {
                // 确认
                qDebug() << "[LOCAL CAN] Control transfer confirmed:" << controlPositionCN(from)
                         << "->" << controlPositionCN(to);
                m_inLocalControl = (to == CONTROL_LOCAL);
                m_dataModel->setCurrentControl(to);
            } else if (msg->requestType == 2) {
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
    QByteArray payload(reinterpret_cast<const char*>(frame.data), frame.dlc);
    processCanMessage(frame.id, payload);
}

void LocalController::sendCanMessage(CanFunctionType func, DpuNodeId dst, const QByteArray &data)
{
    CanFrame frame;
    frame.id = CanFrame::makeCanId(func, NODE_MEI, dst);
    frame.dlc = static_cast<uint8_t>(qMin(data.size(), 8));
    memset(frame.data, 0, 8);
    memcpy(frame.data, data.constData(), frame.dlc);
    
    qDebug() << "[LOCAL CAN] TX: func=0x" << QString::number(func, 16)
             << " src=MEI dst=" << dpuNodeName(dst)
             << " len=" << frame.dlc;
    
    emit sendCanFrame(frame);
}

void LocalController::sendTransferResponse(ControlPosition from, ControlPosition to, int responseType)
{
    QByteArray data;
    data.resize(8);
    data.fill(0);
    CanMsgTransferReq *req = reinterpret_cast<CanMsgTransferReq*>(data.data());
    req->fromPosition = static_cast<uint8_t>(CONTROL_LOCAL);
    req->toPosition = static_cast<uint8_t>(to);
    req->requestType = static_cast<uint8_t>(responseType);
    
    // 确定目标节点
    DpuNodeId dstNode = NODE_BROADCAST;
    if (from == CONTROL_BRIDGE) {
        dstNode = NODE_ACP; // 驾驶台节点
    } else if (from == CONTROL_ECR) {
        dstNode = NODE_MPP; // 集控室节点
    }
    
    sendCanMessage(CAN_FUNC_TRANSFER_REQ, dstNode, data);
    
    qDebug() << "[LOCAL CAN] Transfer response: from=" << controlPositionCN(from)
             << " to=" << controlPositionCN(to)
             << " type=" << (responseType == 1 ? "confirm" : "reject");
}
