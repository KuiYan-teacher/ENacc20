#include "ecr_controller.h"
#include "engine_data.h"
#include "control_position.h"
#include "ecr_config.h"
#include "can_protocol.h"

#ifndef ACC20_NO_CAN_HARDWARE
#include "can_interface.h"
#endif

#include <QDebug>
#include <cstring>

EcrController::EcrController(QObject *parent)
    : QObject(parent)
    , m_dataModel(new EngineDataModel(this))
    , m_ctrlPos(new ControlPositionManager(this))
    , m_config(nullptr)
    , m_dataRefreshTimer(new QTimer(this))
    , m_heartbeatTimer(new QTimer(this))
    , m_currentTelegraphGear(TG_STOP)
{
}

EcrController::~EcrController()
{
}

bool EcrController::initialize(const QString &configPath)
{
    qDebug() << "[EcrController] Initializing ECR DPU...";

    // 1. 创建配置对象并加载
    m_config = new EcrConfig(configPath, this);
    m_config->load();
    m_dataModel->setMinRpmLimit(m_config->minStableRpm());
    m_dataModel->setMaxRpmLimit(m_config->maxRpm());

    // 2. 连接信号
    connectSignals();
    connectDemoSignals();

    // 3. 设置初始状态
    m_dataModel->setSetpointRpm(0);
    m_dataModel->setLeverPosition(0);
    m_dataModel->setStartAirPressure(30);
    m_dataModel->setCurrentControl(CONTROL_ECR);

    SystemFlags flags = createEmptySystemFlags();
    flags.systemReady = true;
    flags.engineReady = true;
    flags.atSea = false;
    m_dataModel->setSystemFlags(flags);

    // 4. 启动数据刷新定时器
    m_dataRefreshTimer->start(50);

    // 5. 启动心跳定时器（每秒发送一次心跳）
    m_heartbeatTimer->start(1000);

    emit initialized(true);
    qDebug() << "[EcrController] Initialized successfully."
             << "Node: ECR (ID:" << m_config->nodeId() << ")"
             << "PBT: NODE_PBT(0x08), MPP: NODE_MPP(0x09)";
    return true;
}

void EcrController::connectSignals()
{
    // ===================== 控制权切换 =====================
    connect(m_ctrlPos, &ControlPositionManager::controlChanged,
            this, [this](ControlPosition prev, ControlPosition curr) {
        Q_UNUSED(prev)
        m_dataModel->setCurrentControl(curr);
        qDebug() << "[EcrController] Control changed to"
                 << ControlPositionManager::positionName(curr);
        
        // 广播控制权状态变化到所有节点
        QByteArray data;
        data.resize(8);
        data.fill(0);
        CanMsgTransferReq *req = reinterpret_cast<CanMsgTransferReq*>(data.data());
        req->fromPosition = static_cast<uint8_t>(prev);
        req->toPosition = static_cast<uint8_t>(curr);
        req->requestType = 1; // 确认
        sendCanMessage(CAN_FUNC_TRANSFER_REQ, NODE_BROADCAST, data);
    });

    // ===================== 数据刷新 =====================
    connect(m_dataRefreshTimer, &QTimer::timeout,
            this, [this]() {
        // 实际部署时从 CAN 总线周期读取数据
        // 开发阶段由模拟数据驱动
    });

    // ===================== 心跳发送 =====================
    connect(m_heartbeatTimer, &QTimer::timeout,
            this, [this]() {
        // 发送 MPP 节点心跳
        QByteArray heartbeatData;
        heartbeatData.resize(8);
        heartbeatData.fill(0);
        CanMsgHeartbeat *hb = reinterpret_cast<CanMsgHeartbeat*>(heartbeatData.data());
        hb->nodeId = NODE_MPP;
        hb->canAStatus = 0;
        hb->canBStatus = 0;
        hb->uptime = 0;
        sendCanMessage(CAN_FUNC_HEARTBEAT, NODE_BROADCAST, heartbeatData);
    });
}

void EcrController::connectDemoSignals()
{
    // 控制权请求时自动确认（演示模式）
    connect(m_ctrlPos, &ControlPositionManager::transferRequested,
            this, [this](ControlPosition from, ControlPosition to) {
        qDebug() << "[DEMO] Auto-confirming transfer from"
                 << ControlPositionManager::positionName(from)
                 << "to" << ControlPositionManager::positionName(to);
        QTimer::singleShot(300, this, [this, from, to]() {
            m_ctrlPos->confirmTransfer(from, to);
        });
    });
}

// ============================================================
// 按钮式车钟操作
// ============================================================
void EcrController::sendTelegraphCommand(TelegraphGear gear)
{
    m_currentTelegraphGear = gear;

    // 构造车钟 CAN 消息（按钮式车钟格式）
    QByteArray data;
    data.resize(8);
    data.fill(0);
    CanMsgTelegraph *telegraph = reinterpret_cast<CanMsgTelegraph*>(data.data());
    telegraph->leverPosition = static_cast<int16_t>(gearNominalRpm(gear));
    telegraph->gear = static_cast<uint8_t>(gear);
    telegraph->auxState = m_dataModel->systemFlags().atSea ? 2 : 1;
    telegraph->inCommand = (m_dataModel->currentControl() == CONTROL_ECR) ? 1 : 0;

    // PBT 节点发送车钟命令
    sendCanMessage(CAN_FUNC_TELEGRAPH, NODE_BROADCAST, data);

    // 更新本地数据模型
    m_dataModel->setLeverPosition(gearNominalRpm(gear));
    m_dataModel->setSetpointRpm(gearNominalRpm(gear));
    m_dataModel->setCurrentGear(gear);

    qDebug() << "[EcrController] PBT telegraph command sent:"
             << gearNameCN(gear) << "(" << gearNominalRpm(gear) << " rpm)";

    emit telegraphCommandSent(gear);
}

void EcrController::sendTelegraphRpm(int rpm)
{
    // 根据转速映射到最近挡位
    TelegraphGear gear = valueToGear(rpm, m_currentTelegraphGear);
    sendTelegraphCommand(gear);
}

// ============================================================
// 控制权管理
// ============================================================
void EcrController::requestControlFromBridge()
{
    if (m_dataModel->currentControl() == CONTROL_ECR) {
        qDebug() << "[EcrController] Already in ECR control";
        return;
    }

    qDebug() << "[EcrController] Requesting control from Bridge to ECR";

    // 发送控制权切换请求 CAN 消息
    QByteArray data;
    data.resize(8);
    data.fill(0);
    CanMsgTransferReq *req = reinterpret_cast<CanMsgTransferReq*>(data.data());
    req->fromPosition = static_cast<uint8_t>(m_dataModel->currentControl());
    req->toPosition = static_cast<uint8_t>(CONTROL_ECR);
    req->requestType = 0; // 请求

    sendCanMessage(CAN_FUNC_TRANSFER_REQ, NODE_ACP, data);

    m_ctrlPos->requestControl(CONTROL_ECR);
    emit controlTransferRequested(m_dataModel->currentControl(), CONTROL_ECR);
}

void EcrController::yieldControlToLocal()
{
    if (m_dataModel->currentControl() != CONTROL_ECR) {
        qDebug() << "[EcrController] Not in ECR control, cannot yield";
        return;
    }

    qDebug() << "[EcrController] Yielding control from ECR to Local";

    // 发送控制权切换请求 CAN 消息
    QByteArray data;
    data.resize(8);
    data.fill(0);
    CanMsgTransferReq *req = reinterpret_cast<CanMsgTransferReq*>(data.data());
    req->fromPosition = static_cast<uint8_t>(CONTROL_ECR);
    req->toPosition = static_cast<uint8_t>(CONTROL_LOCAL);
    req->requestType = 0; // 请求

    sendCanMessage(CAN_FUNC_TRANSFER_REQ, NODE_MEI, data);

    m_ctrlPos->requestControl(CONTROL_LOCAL);
    emit controlTransferRequested(CONTROL_ECR, CONTROL_LOCAL);
}

void EcrController::requestControlChange(ControlPosition target)
{
    m_ctrlPos->requestControl(target);

    // 发送 CAN 控制权切换请求
    QByteArray data;
    data.resize(8);
    data.fill(0);
    CanMsgTransferReq *req = reinterpret_cast<CanMsgTransferReq*>(data.data());
    req->fromPosition = static_cast<uint8_t>(m_dataModel->currentControl());
    req->toPosition = static_cast<uint8_t>(target);
    req->requestType = 0;

    sendCanMessage(CAN_FUNC_TRANSFER_REQ, NODE_BROADCAST, data);
}

// ============================================================
// 转换开关操作
// ============================================================
void EcrController::setLocalSwitchPosition(LocalSwitchPosition pos)
{
    qDebug() << "[EcrController] Local switch set to:" << localSwitchCN(pos);
    m_ctrlPos->setLocalSwitchPosition(pos);

    // 广播转换开关状态变化
    QByteArray data;
    data.resize(8);
    data.fill(0);
    data[0] = static_cast<uint8_t>(pos);
    data[1] = static_cast<uint8_t>(m_ctrlPos->ecrSwitchPosition());
    sendCanMessage(CAN_FUNC_STATUS_DATA, NODE_BROADCAST, data);
}

void EcrController::setEcrSwitchPosition(EcrSwitchPosition pos)
{
    qDebug() << "[EcrController] ECR switch set to:" << ecrSwitchCN(pos);
    m_ctrlPos->setEcrSwitchPosition(pos);

    // 广播转换开关状态变化
    QByteArray data;
    data.resize(8);
    data.fill(0);
    data[0] = static_cast<uint8_t>(m_ctrlPos->localSwitchPosition());
    data[1] = static_cast<uint8_t>(pos);
    sendCanMessage(CAN_FUNC_STATUS_DATA, NODE_BROADCAST, data);
}

LocalSwitchPosition EcrController::localSwitchPosition() const
{
    return m_ctrlPos->localSwitchPosition();
}

EcrSwitchPosition EcrController::ecrSwitchPosition() const
{
    return m_ctrlPos->ecrSwitchPosition();
}

// ============================================================
// 辅车钟
// ============================================================
void EcrController::setAuxTelegraph(AuxTelegraphState state)
{
    m_dataModel->setAuxState(state);

    // 更新系统标志
    SystemFlags flags = m_dataModel->systemFlags();
    flags.atSea = (state == AUX_NAV);
    m_dataModel->setSystemFlags(flags);

    qDebug() << "[EcrController] Aux telegraph set to:"
             << (state == AUX_NAV ? "At Sea" : state == AUX_SBE ? "Stand By" : "FWE");
}

// ============================================================
// 报警管理
// ============================================================
void EcrController::acknowledgeAlarms()
{
    // 确认所有未确认报警
    auto alarms = m_dataModel->allAlarms();
    for (const auto &alarm : alarms) {
        if (alarm.active && !alarm.acknowledged) {
            m_dataModel->acknowledgeAlarm(alarm.id);
        }
    }
    qDebug() << "[EcrController] All alarms acknowledged";
}

void EcrController::cancelSlowdown()
{
    SystemFlags flags = m_dataModel->systemFlags();
    if (flags.slowDownActive) {
        flags.slowDownActive = false;
        m_dataModel->setSystemFlags(flags);
        qDebug() << "[EcrController] Slow down cancelled";
    }
}

void EcrController::cancelShutdown()
{
    SystemFlags flags = m_dataModel->systemFlags();
    if (flags.shutDownActive) {
        flags.shutDownActive = false;
        m_dataModel->setSystemFlags(flags);
        qDebug() << "[EcrController] Shut down cancelled";
    }
}

// ============================================================
// 紧急操作
// ============================================================
void EcrController::emergencyStop()
{
    SystemFlags flags = m_dataModel->systemFlags();
    flags.emergencyStop = true;
    m_dataModel->setSystemFlags(flags);
    m_dataModel->setSetpointRpm(0);
    m_dataModel->setCurrentGear(TG_STOP);

    // 发送紧急停车 CAN 命令
    QByteArray data;
    data.resize(8);
    data.fill(0);
    sendCanMessage(CAN_FUNC_COMMAND, NODE_DGU, data);

    qDebug() << "[EcrController] EMERGENCY STOP activated";
}

void EcrController::resetEmergencyStop()
{
    SystemFlags flags = m_dataModel->systemFlags();
    flags.emergencyStop = false;
    m_dataModel->setSystemFlags(flags);

    qDebug() << "[EcrController] Emergency stop reset";
}

// ============================================================
// CAN 消息处理
// ============================================================
#ifndef ACC20_NO_CAN_HARDWARE
void EcrController::onCanFrameReceived(const QCanBusFrame &frame)
{
    processCanMessage(frame.frameId(), frame.payload());
}
#endif

void EcrController::processCanMessage(quint32 id, const QByteArray &data)
{
    // 解析 CAN ID
    DpuNodeId srcNode = static_cast<DpuNodeId>((id >> 13) & 0xFF);
    DpuNodeId dstNode = static_cast<DpuNodeId>((id >> 5) & 0xFF);
    CanFunctionType func = static_cast<CanFunctionType>((id >> 21) & 0xFF);

    // 只处理目标为 MPP/PBT 或广播的消息
    if (dstNode != NODE_MPP && dstNode != NODE_PBT && dstNode != NODE_BROADCAST) {
        return;
    }

    qDebug() << "[ECR CAN] RX: func=0x" << QString::number(func, 16)
             << " src=" << dpuNodeName(srcNode)
             << " dst=" << dpuNodeName(dstNode)
             << " len=" << data.size();

    switch (func) {
    case CAN_FUNC_RPM_DATA: {
        // 转速数据来自 RPMU1/RPMU2
        if (data.size() >= 8) {
            const CanMsgRpm *msg = reinterpret_cast<const CanMsgRpm*>(data.constData());
            if (msg->status == 1) {
                m_dataModel->setCurrentRpm(msg->currentRpm);
                m_dataModel->setSetpointRpm(msg->setpointRpm);
                qDebug() << "[ECR CAN] RPM: current=" << msg->currentRpm
                         << " setpoint=" << msg->setpointRpm;
            }
        }
        break;
    }

    case CAN_FUNC_PRESSURE_DATA: {
        // 压力数据来自 MEI
        if (data.size() >= 8) {
            const CanMsgPressure *msg = reinterpret_cast<const CanMsgPressure*>(data.constData());
            m_dataModel->setStartAirPressure(msg->startAirPressure);
            qDebug() << "[ECR CAN] Pressure: startAir=" << msg->startAirPressure << " bar";
        }
        break;
    }

    case CAN_FUNC_FUEL_DATA: {
        // 燃油数据来自 DGU
        if (data.size() >= 8) {
            const CanMsgFuel *msg = reinterpret_cast<const CanMsgFuel*>(data.constData());
            m_dataModel->setFuelIndex(msg->fuelIndex);
            qDebug() << "[ECR CAN] Fuel: index=" << msg->fuelIndex << "%";
        }
        break;
    }

    case CAN_FUNC_ALARM_DATA: {
        // 报警数据来自 ESU/MEI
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
            qDebug() << "[ECR CAN] Alarm: id=" << msg->alarmId
                     << " type=" << msg->alarmType << " state=" << msg->alarmState;
        }
        break;
    }

    case CAN_FUNC_STATUS_DATA: {
        // DPU 状态数据
        if (data.size() >= 8) {
            const CanMsgStatus *msg = reinterpret_cast<const CanMsgStatus*>(data.constData());
            qDebug() << "[ECR CAN] Node status:" << dpuNodeName(srcNode)
                     << " state=" << static_cast<int>(msg->nodeState);
        }
        break;
    }

    case CAN_FUNC_HEARTBEAT: {
        // 心跳数据
        if (data.size() >= 8) {
            const CanMsgHeartbeat *msg = reinterpret_cast<const CanMsgHeartbeat*>(data.constData());
            qDebug() << "[ECR CAN] Heartbeat:" << dpuNodeName(srcNode)
                     << " CAN A=" << static_cast<int>(msg->canAStatus)
                     << " CAN B=" << static_cast<int>(msg->canBStatus);
        }
        break;
    }

    case CAN_FUNC_TRANSFER_REQ: {
        // 控制权切换请求
        if (data.size() >= 8) {
            const CanMsgTransferReq *msg = reinterpret_cast<const CanMsgTransferReq*>(data.constData());
            ControlPosition from = static_cast<ControlPosition>(msg->fromPosition);
            ControlPosition to = static_cast<ControlPosition>(msg->toPosition);

            if (msg->requestType == 0) {
                // 请求
                qDebug() << "[ECR CAN] Transfer request:"
                         << ControlPositionManager::positionName(from)
                         << "->" << ControlPositionManager::positionName(to);

                // 检查优先级：高优先级可以无条件取得控制权
                if (ControlPositionManager::priority(to) > ControlPositionManager::priority(m_dataModel->currentControl())) {
                    // 高优先级请求，直接接受
                    qDebug() << "[ECR CAN] Higher priority request - auto accepting";
                    ControlPosition prevPos = m_dataModel->currentControl();
                    m_ctrlPos->forceSwitch(to);
                    m_dataModel->setCurrentControl(to);

                    // 广播确认
                    QByteArray respData;
                    respData.resize(8);
                    respData.fill(0);
                    CanMsgTransferReq *resp = reinterpret_cast<CanMsgTransferReq*>(respData.data());
                    resp->fromPosition = static_cast<uint8_t>(prevPos);
                    resp->toPosition = static_cast<uint8_t>(to);
                    resp->requestType = 1; // 确认
                    sendCanMessage(CAN_FUNC_TRANSFER_REQ, NODE_BROADCAST, respData);
                } else {
                    // 低优先级或同级请求，需要确认
                    // 自动确认控制权请求（演示模式）
                    m_ctrlPos->confirmTransfer(from, to);

                    // 发送确认响应
                    sendTransferResponse(to, 1); // 1 = 确认
                }
            } else if (msg->requestType == 1) {
                // 确认
                qDebug() << "[ECR CAN] Transfer confirmed:" << ControlPositionManager::positionName(from)
                         << "->" << ControlPositionManager::positionName(to);
                m_ctrlPos->confirmTransfer(from, to);
                m_dataModel->setCurrentControl(to);
            } else if (msg->requestType == 2) {
                // 拒绝
                qDebug() << "[ECR CAN] Transfer rejected";
                m_ctrlPos->rejectTransfer(from, to);
            }
        }
        break;
    }

    default:
        break;
    }
}

void EcrController::handleCanFrame(const CanFrame &frame)
{
    QByteArray payload(reinterpret_cast<const char*>(frame.data), frame.dlc);
    processCanMessage(frame.id, payload);
}

void EcrController::sendCanMessage(CanFunctionType func, DpuNodeId dst, const QByteArray &data)
{
    CanFrame frame;
    frame.id = CanFrame::makeCanId(func, NODE_MPP, dst);
    frame.dlc = static_cast<uint8_t>(qMin(data.size(), 8));
    memset(frame.data, 0, 8);
    memcpy(frame.data, data.constData(), frame.dlc);
    
    qDebug() << "[ECR CAN] TX: func=0x" << QString::number(func, 16)
             << " src=MPP dst=" << dpuNodeName(dst)
             << " len=" << frame.dlc;
    
    emit sendCanFrame(frame);
}

void EcrController::sendTransferResponse(ControlPosition to, int responseType)
{
    QByteArray data;
    data.resize(8);
    data.fill(0);
    CanMsgTransferReq *req = reinterpret_cast<CanMsgTransferReq*>(data.data());
    req->fromPosition = static_cast<uint8_t>(CONTROL_ECR);
    req->toPosition = static_cast<uint8_t>(to);
    req->requestType = static_cast<uint8_t>(responseType);
    
    // 确定目标节点
    DpuNodeId dstNode = NODE_BROADCAST;
    if (to == CONTROL_BRIDGE) {
        dstNode = NODE_ACP; // 驾驶台节点
    } else if (to == CONTROL_LOCAL) {
        dstNode = NODE_MEI; // 机旁节点
    }
    
    sendCanMessage(CAN_FUNC_TRANSFER_REQ, dstNode, data);
    
    qDebug() << "[ECR CAN] Transfer response: to=" << ControlPositionManager::positionName(to)
             << " type=" << (responseType == 1 ? "confirm" : "reject");
}
