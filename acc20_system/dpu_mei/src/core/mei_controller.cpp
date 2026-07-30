#include "mei_controller.h"
#include <QDebug>

// ============================================================
// ACC20 主机接口DPU控制器实现
// ============================================================

MeiController::MeiController(QObject *parent)
    : DpuBase(NODE_MEI, QStringLiteral("MEI"), parent)
    , m_engineLogic(new EngineLogic(this))
    , m_sensor(new SensorInterface(this))
    , m_actuator(new ActuatorInterface(this))
    , m_config(nullptr)
    , m_authority(new ControlAuthorityManager(this))
{
}

MeiController::~MeiController()
{
}

DpuNodeId MeiController::getNodeId() const
{
    return NODE_MEI;
}

bool MeiController::initialize()
{
    return initialize(QStringLiteral("mei_config.ini"));
}

bool MeiController::initialize(const QString &configPath)
{
    qDebug() << "[MEI] 初始化主机接口DPU...";

    // 加载配置
    m_config = new MeiConfig(configPath, this);
    m_config->load();

    // 初始化传感器接口
    if (!m_sensor->initialize()) {
        qCritical() << "[MEI] 传感器接口初始化失败";
        return false;
    }

    // 初始化执行机构接口
    if (!m_actuator->initialize()) {
        qCritical() << "[MEI] 执行机构接口初始化失败";
        return false;
    }

    // 设置引擎逻辑参数
    m_engineLogic->setStartTimeout(m_config->startTimeout());
    m_engineLogic->setMaxStartAttempts(m_config->maxStartAttempts());
    m_engineLogic->setStartAirPressureThreshold(
        static_cast<float>(m_config->startAirPressureThreshold()));
    m_engineLogic->setReversingTimeout(m_config->reversingTimeout());
    m_engineLogic->setRunningRpmThreshold(m_config->runningRpmThreshold());

    // 连接内部信号
    connect(m_sensor, &SensorInterface::sensorDataUpdated,
            this, &MeiController::onSensorDataUpdated);

    connect(m_engineLogic, &EngineLogic::actuatorCommand,
            this, &MeiController::onActuatorCommand);

    connect(m_engineLogic, &EngineLogic::runStateChanged,
            this, &MeiController::onRunStateChanged);

    connect(m_engineLogic, &EngineLogic::directionChanged,
            this, &MeiController::onDirectionChanged);

    connect(m_engineLogic, &EngineLogic::startFailed,
            this, &MeiController::onStartFailed);

    connect(m_engineLogic, &EngineLogic::alarmTriggered,
            this, [this](int alarmId, const QString &message) {
        sendAlarmData(static_cast<uint16_t>(alarmId),
                      static_cast<uint8_t>(ALARM_WARNING), message);
    });

    // 启动心跳
    startHeartbeat(m_config->heartbeatMs());

    // 启动数据刷新定时器
    m_dataRefreshTimer->start(m_config->dataRefreshMs());

    // 设置节点状态为激活
    setNodeState(DPU_ACTIVE);

    qDebug() << "[MEI] 初始化完成, 节点ID:" << static_cast<int>(NODE_MEI);
    return true;
}

// ===================== CAN 帧处理 =====================

void MeiController::processCanFrame(const CanFrame &frame)
{
    // 检查目标节点是否为本节点或广播
    DpuNodeId dst = frame.targetNode();
    if (dst != NODE_MEI && dst != NODE_BROADCAST) {
        return;
    }

    CanFunctionType func = frame.funcType();

    switch (func) {
    case CAN_FUNC_COMMAND: {
        // 兼容旧通用命令，但仍执行控制权来源校验。
        if (frame.dlc >= 1) {
            uint8_t cmd = frame.data[0];
            const EngineCommandType legacyCommand =
                cmd == 0x05 ? CMD_ESTOP : static_cast<EngineCommandType>(cmd);
            if (!m_authority->isEngineCommandAuthorized(frame.sourceNode(),
                                                         legacyCommand)) {
                qWarning() << "[MEI] 拒绝未授权旧命令，来源"
                           << dpuNodeName(frame.sourceNode());
                break;
            }
            switch (cmd) {
            case 0x01:
                engineStart();
                break;
            case 0x02:
                engineStop();
                break;
            case 0x03:
                engineAhead();
                break;
            case 0x04:
                engineAstern();
                break;
            case 0x05:
                engineEmergencyStop();
                break;
            case 0x06:
                engineReset();
                break;
            default:
                qDebug() << "[MEI] 未知控制命令:" << cmd;
                break;
            }
        }
        break;
    }

    case CAN_FUNC_ENGINE_CMD: {
        // 主机控制命令 (来自 ACP)
        if (frame.dlc >= sizeof(CanMsgEngineCmd)) {
            const CanMsgEngineCmd cmd = frame.as<CanMsgEngineCmd>();
            const auto command = static_cast<EngineCommandType>(cmd.commandType);
            if (!m_authority->isEngineCommandAuthorized(frame.sourceNode(),
                                                         command)) {
                qWarning() << "[MEI] 拒绝未授权主机命令"
                           << engineCommandCN(command) << "来源"
                           << dpuNodeName(frame.sourceNode());
                break;
            }
            switch (command) {
            case CMD_START:
                engineStart();
                break;
            case CMD_STOP:
                engineStop();
                break;
            case CMD_REVERSE:
                if (cmd.targetDirection == 1) {
                    engineAhead();
                } else if (cmd.targetDirection == 2) {
                    engineAstern();
                }
                break;
            case CMD_ESTOP:
                engineEmergencyStop();
                break;
            case CMD_CANCEL_SHUTDOWN:
                engineReset();
                break;
            default:
                break;
            }
        }
        break;
    }

    case CAN_FUNC_TRANSFER_REQ: {
        // 控制权切换请求
        if (frame.dlc >= sizeof(CanMsgTransferReq)) {
            const CanMsgTransferReq req = frame.as<CanMsgTransferReq>();
            QString error;
            if (!m_authority->applyTransfer(req, frame.sourceNode(), &error)) {
                qWarning() << "[MEI] 拒绝控制权事务:" << error;
            } else if (req.requestType == TRANSFER_ACCEPT ||
                       req.requestType == TRANSFER_COMMIT ||
                       req.requestType == TRANSFER_FORCE) {
                qDebug() << "[MEI] 当前控制位置:"
                         << controlPositionCN(m_authority->currentPosition());
            }
        }
        break;
    }

    default:
        break;
    }
}

// ===================== 主机控制方法 =====================

void MeiController::engineStart()
{
    qDebug() << "[MEI] 收到起动命令";
    m_engineLogic->requestStart();
}

void MeiController::engineStop()
{
    qDebug() << "[MEI] 收到停车命令";
    m_engineLogic->requestStop();
}

void MeiController::engineAhead()
{
    qDebug() << "[MEI] 收到正车命令";
    m_engineLogic->requestReverse(DIR_AHEAD);
}

void MeiController::engineAstern()
{
    qDebug() << "[MEI] 收到倒车命令";
    m_engineLogic->requestReverse(DIR_ASTERN);
}

void MeiController::engineEmergencyStop()
{
    qDebug() << "[MEI] 收到紧急停车命令";
    m_engineLogic->emergencyStop();
    m_actuator->emergencyStop();
}

void MeiController::engineReset()
{
    qDebug() << "[MEI] 收到复位命令";
    m_engineLogic->reset();
    m_actuator->resetAll();
}

// ===================== 数据刷新 =====================

void MeiController::onDataRefresh()
{
    // 更新传感器数据
    m_sensor->update();

    // 发送压力数据到 CAN 总线
    sendPressureData();

    // 发送状态
    sendStatus();
}

void MeiController::onSensorDataUpdated()
{
    // 将传感器数据传递给引擎逻辑
    m_engineLogic->updateSensorData(
        m_sensor->startAirPressure(),
        m_sensor->lubeOilPressure(),
        m_sensor->turningGearDisengaged(),
        m_sensor->overspeedSwitch(),
        m_sensor->engineRunning(),
        m_sensor->actualRpm()
    );
}

// ===================== 内部槽 =====================

void MeiController::onActuatorCommand(const QString &command, bool active)
{
    // 将引擎逻辑的执行机构命令转发到实际执行机构
    if (command == "START_VALVE") {
        m_actuator->setStartValve(active);
    } else if (command == "STOP_VALVE") {
        m_actuator->setStopValve(active);
    } else if (command == "AHEAD_REV") {
        m_actuator->setAheadReversingValve(active);
    } else if (command == "ASTERN_REV") {
        m_actuator->setAsternReversingValve(active);
    } else if (command == "FUEL_ON") {
        m_actuator->setFuelControl(true);
    } else if (command == "FUEL_OFF") {
        m_actuator->setFuelControl(false);
    }
}

void MeiController::onRunStateChanged(EngineRunState newState)
{
    QString stateStr;
    switch (newState) {
    case ENGINE_STOPPED:  stateStr = "停车"; break;
    case ENGINE_STARTING: stateStr = "起动中"; break;
    case ENGINE_RUNNING:  stateStr = "运转中"; break;
    case ENGINE_STOPPING: stateStr = "停车中"; break;
    }
    qDebug() << "[MEI] 主机运行状态变化:" << stateStr;
    emit dataUpdated();
}

void MeiController::onDirectionChanged(EngineDirection newDir)
{
    QString dirStr;
    switch (newDir) {
    case DIR_STOP:   dirStr = "停车"; break;
    case DIR_AHEAD:  dirStr = "正车"; break;
    case DIR_ASTERN: dirStr = "倒车"; break;
    }
    qDebug() << "[MEI] 主机方向变化:" << dirStr;
    emit dataUpdated();
}

void MeiController::onStartFailed(StartFailReason reason)
{
    QString reasonStr;
    switch (reason) {
    case START_FAIL_LOW_AIR:       reasonStr = "起动空气压力不足"; break;
    case START_FAIL_TURNING_GEAR:  reasonStr = "盘车机未脱开"; break;
    case START_FAIL_LOW_LUBE_OIL: reasonStr = "滑油压力过低"; break;
    case START_FAIL_TIMEOUT:      reasonStr = "起动超时"; break;
    case START_FAIL_MAX_ATTEMPTS: reasonStr = "超过最大起动次数"; break;
    case START_FAIL_OVERSPEED:    reasonStr = "超速保护"; break;
    default:                      reasonStr = "未知"; break;
    }
    qDebug() << "[MEI] 起动失败:" << reasonStr;
}

// ===================== CAN 发送 =====================

void MeiController::sendPressureData()
{
    CanMsgPressure msg;
    std::memset(&msg, 0, sizeof(msg));
    msg.startAirPressure = static_cast<int16_t>(m_sensor->startAirPressure() * 10);
    msg.scavengePressure = static_cast<int16_t>(m_sensor->scavengePressure() * 10);
    msg.status = 1;

    CanFrame frame;
    frame.from(msg);
    frame.id = CanFrame::makeCanId(CAN_FUNC_PRESSURE_DATA, NODE_MEI,
                                    NODE_BROADCAST);
    sendCanFrame(frame);
}

void MeiController::sendAlarmData(uint16_t alarmId, uint8_t alarmType,
                                   const QString &message)
{
    CanMsgAlarm msg;
    std::memset(&msg, 0, sizeof(msg));
    msg.alarmId = alarmId;
    msg.alarmType = alarmType;
    msg.alarmState = 1;  // 激活
    msg.cancellable = 1;  // 可取消

    CanFrame frame;
    frame.from(msg);
    frame.id = CanFrame::makeCanId(CAN_FUNC_ALARM_DATA, NODE_MEI,
                                    NODE_ACP);
    sendCanFrame(frame);

    qDebug() << "[MEI] 发送报警: ID=" << alarmId
             << "类型=" << alarmType
             << "描述:" << message;
}
