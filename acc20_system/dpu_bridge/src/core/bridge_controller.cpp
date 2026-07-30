/*
 * @file bridge_controller.cpp
 * @brief 驾驶台控制器实现
 *
 * 驾驶台DPU的核心控制器实现
 * 负责初始化各子系统、处理CAN消息、发送车钟/主机命令
 */
#include "bridge_controller.h"
#include "engine_data.h"
#include "control_position.h"
#include "alarm_manager.h"
#include "../config/bridge_config.h"

#include <QDebug>
#include <cmath>
#include <cstring>

// ============================================================
// 构造/析构
// ============================================================

BridgeController::BridgeController(QObject *parent)
    : DpuBase(NODE_ACP, QStringLiteral("ACP"), parent)
    , m_dataModel(new EngineDataModel(this))
    , m_ctrlPos(new ControlPositionManager(this))
    , m_alarmMgr(new AlarmManager(m_dataModel, this))
    , m_config(nullptr)
{
}

BridgeController::~BridgeController()
{
}

// 处理来自 CanInterface 的帧
void BridgeController::handleCanFrame(const CanFrame &frame)
{
    processCanFrame(frame);
}

// DpuBase 接口实现
void BridgeController::processCanFrame(const CanFrame &frame)
{
    QByteArray payload(reinterpret_cast<const char*>(frame.data), frame.dlc);
    processCanFrameInternal(frame.id, payload);
}

// ============================================================
// 初始化
// ============================================================
bool BridgeController::initialize(const QString &configPath)
{
    qDebug() << "[BridgeController] Initializing Bridge DPU (NODE_ACP = 0x0A)...";

    // 1. 加载配置
    const QString resolvedPath = configPath.isEmpty()
                               ? QStringLiteral("bridge_config.ini")
                               : configPath;
    m_config = new BridgeConfig(resolvedPath, this);
    m_config->load();
    m_dataModel->setMinRpmLimit(m_config->minStableRpm());
    m_dataModel->setMaxRpmLimit(m_config->maxRpm());
    m_dataModel->setCriticalRpmRange(m_config->criticalRpmLow(),
                                      m_config->criticalRpmHigh());

    // 2. 连接信号
    connectSignals();
    connectDemoSignals();

    // 3. CAN 接口由 main 创建并通过 DpuBase::setCanInterface 注入
    QString can0If = m_config->can0Interface();
    QString can1If = m_config->can1Interface();
    qDebug() << "[BridgeController] CAN 接口: CAN0 =" << can0If << " CAN1 =" << can1If;

    // 4. 启动数据刷新定时器（50ms周期）
    m_dataRefreshTimer->start(50);

    // 5. 启动心跳（使用DpuBase基类的心跳机制）
    startHeartbeat(100);

    // 6. 设置初始状态
    m_dataModel->setSetpointRpm(0);
    m_dataModel->setLeverPosition(0);
    m_dataModel->setStartAirPressure(30);
    m_dataModel->setCurrentControl(CONTROL_BRIDGE);

    SystemFlags flags = createEmptySystemFlags();
    flags.systemReady = true;
    flags.engineReady = true;
    flags.atSea = true;
    m_dataModel->setSystemFlags(flags);

    // 设置节点状态为激活
    setNodeState(DPU_ACTIVE);

    emit initialized(true);
    qDebug() << "[BridgeController] Initialized successfully."
             << "Node: ACP (ID:" << static_cast<int>(getNodeId()) << ")"
             << "Type:" << m_config->nodeType();
    return true;
}

// ============================================================
// 信号连接
// ============================================================
void BridgeController::connectSignals()
{
    // ===================== 控制权切换 =====================
    connect(m_ctrlPos, &ControlPositionManager::controlChanged,
            this, [this](ControlPosition prev, ControlPosition curr) {
        Q_UNUSED(prev)
        m_dataModel->setCurrentControl(curr);
        qDebug() << "[BridgeController] Control changed to"
                 << ControlPositionManager::positionName(curr);
    });

    // 数据刷新
    connect(m_dataRefreshTimer, &QTimer::timeout,
            this, &BridgeController::onDataRefresh);

    // 状态变化通知
    connect(this, &BridgeController::nodeStateChanged,
            this, [this](DpuNodeId nodeId, DpuNodeState state) {
        Q_UNUSED(nodeId)
        qDebug() << "[BridgeController] Node state changed to:" << dpuStateString(state);
    });
}

void BridgeController::connectDemoSignals()
{
    // 演示模式：控制权请求时打印日志
    // 实际确认由UI处理
    connect(m_ctrlPos, &ControlPositionManager::transferRequested,
            this, [this](ControlPosition from, ControlPosition to) {
        qDebug() << "[DEMO] Transfer requested from"
                 << ControlPositionManager::positionName(from)
                 << "to" << ControlPositionManager::positionName(to)
                 << "- waiting for UI confirmation";
        // 转发信号给UI
        emit transferRequested(static_cast<int>(from), static_cast<int>(to));
    });
}

// ============================================================
// 操作接口
// ============================================================
void BridgeController::updateLeverPosition(int pos)
{
    qWarning() << "[BridgeController] updateLeverPosition called: pos=" << pos;

    if (!m_dataModel) {
        qCritical() << "[BridgeController] updateLeverPosition: m_dataModel is null";
        return;
    }

    if (!m_canInterface) {
        qCritical() << "[BridgeController] updateLeverPosition: m_canInterface is null";
        return;
    }

    qWarning() << "[BridgeController] updateLeverPosition: CAN connected="
               << m_canInterface->isConnected();

    m_dataModel->setLeverPosition(pos);
    m_dataModel->setSetpointRpm(pos);

    int gear = (pos == 0 ? 5 : (pos > 0 ? 5 - qMin(5, pos / 24) : 5 + qMin(5, -pos / 24)));
    int auxState = m_dataModel->systemFlags().atSea ? 2 : 1;
    sendTelegraphCommand(pos, gear, auxState);
}

void BridgeController::requestControlChange(int target)
{
    qWarning() << "[BridgeController] requestControlChange called: target=" << target;

    if (!m_ctrlPos) {
        qCritical() << "[BridgeController] requestControlChange: m_ctrlPos is null";
        return;
    }
    ControlPosition pos = static_cast<ControlPosition>(target);

    // 发送控制权切换请求CAN消息
    sendTransferRequest(m_dataModel->currentControl(), pos, 0); // 0 = 请求

    m_ctrlPos->requestControl(pos);
}

void BridgeController::confirmControlTransfer(int toPosition)
{
    ControlPosition to = static_cast<ControlPosition>(toPosition);
    ControlPosition from = m_dataModel->currentControl();

    qDebug() << "[BridgeController] Confirming transfer to" << ControlPositionManager::positionName(to);

    // 发送确认CAN消息
    sendTransferRequest(from, to, 1); // 1 = 确认

    // 执行切换
    m_ctrlPos->confirmTransfer(from, to);
    m_dataModel->setCurrentControl(to);
}

void BridgeController::rejectControlTransfer(int toPosition)
{
    ControlPosition to = static_cast<ControlPosition>(toPosition);
    ControlPosition from = m_dataModel->currentControl();

    qDebug() << "[BridgeController] Rejecting transfer to" << ControlPositionManager::positionName(to);

    // 发送拒绝CAN消息
    sendTransferRequest(from, to, 2); // 2 = 拒绝

    // 拒绝切换
    m_ctrlPos->rejectTransfer(from, to);
}

// ============================================================
// 转换开关状态同步
// ============================================================
void BridgeController::setLocalSwitchPosition(LocalSwitchPosition pos)
{
    qDebug() << "[BridgeController] Local switch position synced:" << localSwitchCN(pos);
    m_ctrlPos->setLocalSwitchPosition(pos);
}

void BridgeController::setEcrSwitchPosition(EcrSwitchPosition pos)
{
    qDebug() << "[BridgeController] ECR switch position synced:" << ecrSwitchCN(pos);
    m_ctrlPos->setEcrSwitchPosition(pos);
}

LocalSwitchPosition BridgeController::localSwitchPosition() const
{
    return m_ctrlPos->localSwitchPosition();
}

EcrSwitchPosition BridgeController::ecrSwitchPosition() const
{
    return m_ctrlPos->ecrSwitchPosition();
}

void BridgeController::emergencyStop()
{
    if (!m_alarmMgr) {
        qCritical() << "[BridgeController] emergencyStop: m_alarmMgr is null";
        return;
    }
    m_alarmMgr->triggerEmergencyStop();
}

void BridgeController::resetEmergencyStop()
{
    if (!m_alarmMgr) {
        qCritical() << "[BridgeController] resetEmergencyStop: m_alarmMgr is null";
        return;
    }
    m_alarmMgr->resetEmergencyStop();
}

void BridgeController::acknowledgeAlarms()
{
    if (!m_alarmMgr) {
        qCritical() << "[BridgeController] acknowledgeAlarms: m_alarmMgr is null";
        return;
    }
    m_alarmMgr->acknowledgeAllAlarms();
}

void BridgeController::cancelSlowdown()
{
    if (!m_alarmMgr) {
        qCritical() << "[BridgeController] cancelSlowdown: m_alarmMgr is null";
        return;
    }
    m_alarmMgr->cancelSlowdown();
}

void BridgeController::cancelShutdown()
{
    if (!m_alarmMgr) {
        qCritical() << "[BridgeController] cancelShutdown: m_alarmMgr is null";
        return;
    }
    m_alarmMgr->cancelShutdown();
}

// ============================================================
// CAN消息处理（内部方法）
// ============================================================
void BridgeController::processCanFrameInternal(quint32 id, const QByteArray &data)
{
    DpuNodeId srcNode = static_cast<DpuNodeId>((id >> 13) & 0xFF);
    DpuNodeId dstNode = static_cast<DpuNodeId>((id >> 5) & 0xFF);
    CanFunctionType func = static_cast<CanFunctionType>((id >> 21) & 0xFF);

    // 只处理目标为本节点（ACP）或广播的消息
    if (dstNode != NODE_ACP && dstNode != NODE_BROADCAST) {
        return;
    }

    qDebug() << "[CAN] RX: func=0x" << QString::number(func, 16)
             << " src=" << dpuNodeName(srcNode) << "(ID:" << static_cast<int>(srcNode) << ")"
             << " dst=" << dpuNodeName(dstNode) << "(ID:" << static_cast<int>(dstNode) << ")"
             << " len=" << data.size();

    switch (func) {
    case CAN_FUNC_RPM_DATA: {
        // 转速数据来自 RPMU1/RPMU2
        if (data.size() >= 8) {
            CanMsgRpm msg{};
            std::memcpy(&msg, data.constData(), sizeof(msg));
            if (msg.status == 1) {
                m_dataModel->setCurrentRpm(msg.currentRpm);
                m_dataModel->setSetpointRpm(msg.setpointRpm);
                qDebug() << "[CAN] RPM data: current=" << msg.currentRpm
                         << " setpoint=" << msg.setpointRpm;
            }
        }
        break;
    }

    case CAN_FUNC_PRESSURE_DATA: {
        // 压力数据来自 MEI
        if (data.size() >= 8) {
            CanMsgPressure msg{};
            std::memcpy(&msg, data.constData(), sizeof(msg));
            m_dataModel->setStartAirPressure(msg.startAirPressure);
            qDebug() << "[CAN] Pressure data: startAir=" << msg.startAirPressure << " bar";
        }
        break;
    }

    case CAN_FUNC_FUEL_DATA: {
        // 燃油数据来自 DGU
        if (data.size() >= 8) {
            CanMsgFuel msg{};
            std::memcpy(&msg, data.constData(), sizeof(msg));
            m_dataModel->setFuelIndex(msg.fuelIndex);
            qDebug() << "[CAN] Fuel data: index=" << msg.fuelIndex << "%";
        }
        break;
    }

    case CAN_FUNC_ALARM_DATA: {
        // 报警数据来自 ESU/MEI
        if (data.size() >= 8) {
            CanMsgAlarm msg{};
            std::memcpy(&msg, data.constData(), sizeof(msg));
            AlarmType type = static_cast<AlarmType>(msg.alarmType);
            bool active = (msg.alarmState == 1);
            if (active) {
                m_alarmMgr->triggerAlarm(msg.alarmId,
                    QString("CAN Alarm %1").arg(msg.alarmId), type);
            } else {
                m_alarmMgr->clearAlarm(msg.alarmId);
            }
            qDebug() << "[CAN] Alarm data: id=" << msg.alarmId
                     << " type=" << msg.alarmType << " state=" << msg.alarmState;
        }
        break;
    }

    case CAN_FUNC_TRANSFER_REQ: {
        // 控制权切换请求
        if (data.size() >= 8) {
            CanMsgTransferReq msg{};
            std::memcpy(&msg, data.constData(), sizeof(msg));
            ControlPosition from = static_cast<ControlPosition>(msg.fromPosition);
            ControlPosition to = static_cast<ControlPosition>(msg.toPosition);
            int reqType = msg.requestType;

            if (reqType == 0) {
                // 请求
                qDebug() << "[CAN] Transfer request: from=" << controlPositionCN(from)
                         << " to=" << controlPositionCN(to);

                // 检查是否需要确认
                if (m_ctrlPos->needsConfirmation(m_dataModel->currentControl(), to)) {
                    // 需要确认，发出信号给UI
                    qDebug() << "[CAN] Transfer requires confirmation";
                    emit transferRequested(static_cast<int>(from), static_cast<int>(to));
                } else {
                    // 不需要确认，直接切换
                    qDebug() << "[CAN] Transfer auto-accepted (no confirmation needed)";
                    ControlPosition prevPos = m_dataModel->currentControl();
                    m_ctrlPos->forceSwitch(to);
                    m_dataModel->setCurrentControl(to);
                }
            } else if (reqType == TRANSFER_ACCEPT ||
                       reqType == TRANSFER_COMMIT ||
                       reqType == TRANSFER_FORCE) {
                // 已提交或机旁强制切换，from/to 始终保持原位置→目标位置。
                qDebug() << "[CAN] Transfer confirmed: from=" << controlPositionCN(from)
                         << " to=" << controlPositionCN(to);
                m_ctrlPos->forceSwitch(to);
                m_dataModel->setCurrentControl(to);
            } else if (reqType == 2) {
                // 拒绝
                qDebug() << "[CAN] Transfer rejected";
                m_ctrlPos->rejectTransfer(to, from);
            }
        }
        break;
    }

    case CAN_FUNC_STATUS_DATA: {
        // DPU 状态数据（包含转换开关状态同步）
        if (data.size() >= 8) {
            CanMsgStatus msg{};
            std::memcpy(&msg, data.constData(), sizeof(msg));
            qDebug() << "[CAN] Node status:" << dpuNodeName(srcNode)
                     << " state=" << static_cast<int>(msg.nodeState);

            // LCP/MPP 使用 CanMsgSwitchState 的 bytes 0..2 同步转换开关。
            if (srcNode == NODE_LCP || srcNode == NODE_MPP) {
                if (data.size() >= static_cast<int>(sizeof(CanMsgSwitchState))) {
                    CanMsgSwitchState switchState{};
                    std::memcpy(&switchState, data.constData(), sizeof(switchState));
                    LocalSwitchPosition localSw =
                        static_cast<LocalSwitchPosition>(switchState.localSwitch);
                    EcrSwitchPosition ecrSw =
                        static_cast<EcrSwitchPosition>(switchState.ecrSwitch);
                    qDebug() << "[CAN] Switch states: local=" << localSwitchCN(localSw)
                             << " ecr=" << ecrSwitchCN(ecrSw);
                    m_ctrlPos->setLocalSwitchPosition(localSw);
                    m_ctrlPos->setEcrSwitchPosition(ecrSw);
                }
            }
        }
        break;
    }

    case CAN_FUNC_HEARTBEAT: {
        // 心跳数据
        qDebug() << "[CAN] Heartbeat from" << dpuNodeName(srcNode);
        break;
    }

    default:
        break;
    }
}

// ============================================================
// CAN消息发送
// ============================================================
void BridgeController::sendTelegraphCommand(int leverPos, int gear, int auxState)
{
    CanMsgTelegraph telegraph;
    std::memset(&telegraph, 0, sizeof(telegraph));
    telegraph.leverPosition = static_cast<int16_t>(leverPos);
    telegraph.gear = static_cast<uint8_t>(gear);
    telegraph.auxState = static_cast<uint8_t>(auxState);
    telegraph.inCommand = 1;

    CanFrame frame;
    frame.from(telegraph);
    frame.id = CanFrame::makeCanId(CAN_FUNC_TELEGRAPH, NODE_ACP, NODE_BROADCAST);

    qWarning() << "[BridgeController] Telegraph TX: lever=" << leverPos
               << " gear=" << gear << " aux=" << auxState
               << " CAN-ID=0x" << QString::number(frame.id, 16);

    DpuBase::sendCanFrame(frame);
}

void BridgeController::sendEngineCommand(int command, int param)
{
    CanMsgEngineCmd cmd;
    std::memset(&cmd, 0, sizeof(cmd));
    cmd.commandType = static_cast<uint8_t>(command);
    cmd.param1 = static_cast<uint8_t>(param);

    CanFrame frame;
    frame.from(cmd);
    const DpuNodeId destination =
        command == static_cast<int>(CMD_ESTOP) ? NODE_BROADCAST : NODE_MEI;
    frame.id = CanFrame::makeCanId(CAN_FUNC_ENGINE_CMD, NODE_ACP, destination);
    DpuBase::sendCanFrame(frame);

    qDebug() << "[BridgeController] Engine command sent: cmd=" << command
             << " param=" << param;

}

void BridgeController::sendTransferRequest(ControlPosition from, ControlPosition to, int requestType)
{
    CanMsgTransferReq req;
    std::memset(&req, 0, sizeof(req));
    req.fromPosition = static_cast<uint8_t>(from);
    req.toPosition = static_cast<uint8_t>(to);
    req.requestType = static_cast<uint8_t>(requestType);

    CanFrame frame;
    frame.from(req);
    
    // 确定目标节点
    DpuNodeId dstNode = NODE_BROADCAST;
    if (to == CONTROL_LOCAL) {
        dstNode = NODE_LCP; // 机旁控制节点
    } else if (to == CONTROL_ECR) {
        dstNode = NODE_MPP; // 集控室节点
    }
    
    frame.id = CanFrame::makeCanId(CAN_FUNC_TRANSFER_REQ, NODE_ACP, dstNode);

    qWarning() << "[BridgeController] Transfer request TX: from=" 
               << controlPositionCN(from) << " to=" << controlPositionCN(to)
               << " type=" << requestType
               << " CAN-ID=0x" << QString::number(frame.id, 16);

    DpuBase::sendCanFrame(frame);
}

void BridgeController::onDataRefresh()
{
    // 实际部署时此定时器用于从 CAN 总线周期读取数据
    // 开发阶段数据由外部DPU模拟器或测试工具提供
}
