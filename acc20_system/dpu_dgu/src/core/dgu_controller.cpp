#include "dgu_controller.h"
#include <QDebug>
#include <cmath>

// ============================================================
// ACC20 数字调速器DPU控制器实现
// ============================================================

DguController::DguController(QObject *parent)
    : DpuBase(NODE_DGU, QStringLiteral("DGU"), parent)
    , m_pid(new PidController(this))
    , m_actuator(new FuelActuator(this))
    , m_config(nullptr)
    , m_authority(new ControlAuthorityManager(this))
    , m_rpmSetpoint(0)
    , m_actualRpm(0)
    , m_fuelIndex(0.0)
    , m_slowDownLimitRpm(90)
    , m_chiefEngineerLimitRpm(110)
    , m_manualLimitRpm(100)
    , m_slowDownActive(false)
    , m_chiefEngineerLimitActive(false)
    , m_manualLimitActive(false)
{
}

DguController::~DguController()
{
}

DpuNodeId DguController::getNodeId() const
{
    return NODE_DGU;
}

bool DguController::initialize()
{
    return initialize(QStringLiteral("dgu_config.ini"));
}

bool DguController::initialize(const QString &configPath)
{
    qDebug() << "[DGU] 初始化数字调速器DPU...";

    m_config = new DguConfig(configPath, this);

    if (!m_actuator) {
        qCritical() << "[DGU] initialize: m_actuator is null";
        return false;
    }

    if (!m_pid) {
        qCritical() << "[DGU] initialize: m_pid is null";
        return false;
    }

    // 加载配置
    m_config->load();

    // 初始化燃油执行器
    if (!m_actuator->initialize()) {
        qCritical() << "[DGU] 燃油执行器初始化失败";
        return false;
    }

    // 设置 PID 参数
    m_pid->setGains(m_config->pidKp(), m_config->pidKi(), m_config->pidKd());
    m_pid->setOutputLimits(m_config->pidOutputMin(), m_config->pidOutputMax());
    m_pid->setSampleTime(m_config->pidSampleTimeMs());
    m_pid->setIntegralLimit(m_config->pidIntegralLimit());

    // 设置转速限制
    m_slowDownLimitRpm = m_config->slowDownLimit();
    m_chiefEngineerLimitRpm = m_config->chiefEngineerLimit();
    m_manualLimitRpm = m_config->manualLimit();

    // 连接内部信号
    connect(m_pid, &PidController::outputChanged,
            this, &DguController::onPidOutputChanged);

    connect(m_actuator, &FuelActuator::fuelIndexChanged,
            this, &DguController::onFuelIndexChanged);

    // 启动心跳
    startHeartbeat(m_config->heartbeatMs());

    // 启动 PID 控制定时器 (50ms)
    m_dataRefreshTimer->start(m_config->dataRefreshMs());

    // 设置节点状态为激活
    setNodeState(DPU_ACTIVE);

    qDebug() << "[DGU] 初始化完成, 节点ID:" << static_cast<int>(NODE_DGU)
             << "PID: Kp=" << m_config->pidKp()
             << "Ki=" << m_config->pidKi()
             << "Kd=" << m_config->pidKd();

    return true;
}

// ===================== CAN 帧处理 =====================

void DguController::processCanFrame(const CanFrame &frame)
{
    // 检查目标节点是否为本节点或广播
    DpuNodeId dst = frame.targetNode();
    if (dst != NODE_DGU && dst != NODE_BROADCAST) {
        return;
    }

    CanFunctionType func = frame.funcType();

    switch (func) {
    case CAN_FUNC_RPM_DATA: {
        // 转速数据 (来自 RPMU)
        if (frame.sourceNode() != NODE_RPMU1 &&
            frame.sourceNode() != NODE_RPMU2) {
            qWarning() << "[DGU] 拒绝非 RPMU 转速数据";
            break;
        }
        if (frame.dlc >= sizeof(CanMsgRpm)) {
            const CanMsgRpm &msg = frame.as<CanMsgRpm>();
            if (msg.status == 1) {
                updateActualRpm(msg.currentRpm);
            }
        }
        break;
    }

    case CAN_FUNC_TELEGRAPH: {
        // 车钟数据 (来自 LTU/ACP) — 作为转速设定值
        if (!m_authority->isCommandSourceAuthorized(frame.sourceNode())) {
            qWarning() << "[DGU] 拒绝非当前控制位置车钟命令，来源"
                       << dpuNodeName(frame.sourceNode());
            break;
        }
        if (frame.dlc >= sizeof(CanMsgTelegraph)) {
            const CanMsgTelegraph &msg = frame.as<CanMsgTelegraph>();
            setRpmSetpoint(msg.leverPosition);
        }
        break;
    }

    case CAN_FUNC_COMMAND: {
        // 通用控制命令
        if (frame.dlc >= 1) {
            uint8_t cmd = frame.data[0];
            const EngineCommandType authCommand =
                cmd == 0x03 ? CMD_ESTOP : CMD_SET_RPM;
            if (!m_authority->isEngineCommandAuthorized(frame.sourceNode(),
                                                         authCommand)) {
                qWarning() << "[DGU] 拒绝未授权通用命令";
                break;
            }
            switch (cmd) {
            case 0x01: // 手动模式
                setManualMode(true);
                break;
            case 0x02: // 自动模式
                setManualMode(false);
                break;
            case 0x03: // 紧急停车
                emergencyStop();
                break;
            case 0x04: // 清除限制
                clearAllLimits();
                break;
            default:
                break;
            }
        }
        break;
    }

    case CAN_FUNC_ENGINE_CMD: {
        // 主机控制命令 (来自 ACP 或 ESU)
        if (frame.dlc >= sizeof(CanMsgEngineCmd)) {
            const CanMsgEngineCmd cmd = frame.as<CanMsgEngineCmd>();
            const auto command = static_cast<EngineCommandType>(cmd.commandType);
            if (!m_authority->isEngineCommandAuthorized(frame.sourceNode(),
                                                         command)) {
                qWarning() << "[DGU] 拒绝未授权主机命令";
                break;
            }
            switch (command) {
            case CMD_SET_RPM:
                setRpmSetpoint(cmd.targetRpm);
                break;
            case CMD_ESTOP:
                emergencyStop();
                break;
            case CMD_SLOW_DOWN:
                // 故障降速: 设置降速限制
                setSlowDownLimit(m_config->slowDownLimit());
                qDebug() << "[DGU] 收到故障降速命令";
                break;
            case CMD_CANCEL_SLOWDOWN:
                m_slowDownActive = false;
                qDebug() << "[DGU] 故障降速已取消";
                break;
            default:
                break;
            }
        }
        break;
    }

    case CAN_FUNC_TRANSFER_REQ: {
        CanMsgTransferReq request{};
        if (frame.decode(request)) {
            QString error;
            if (!m_authority->applyTransfer(request, frame.sourceNode(), &error)) {
                qWarning() << "[DGU] 拒绝控制权事务:" << error;
            }
        }
        break;
    }

    default:
        break;
    }
}

// ===================== 转速控制 =====================

void DguController::setRpmSetpoint(int rpm)
{
    // 限幅
    if (rpm > m_config->maxRpm()) rpm = m_config->maxRpm();
    if (rpm < m_config->minStableRpm()) rpm = m_config->minStableRpm();

    if (m_rpmSetpoint != rpm) {
        qDebug() << "[DGU] 转速设定值变化:" << m_rpmSetpoint << "->" << rpm;
        m_rpmSetpoint = rpm;
        emit dataUpdated();
    }
}

void DguController::updateActualRpm(int rpm)
{
    if (m_actualRpm != rpm) {
        m_actualRpm = rpm;
    }
}

// ===================== 燃油限制管理 =====================

void DguController::setSlowDownLimit(int rpm)
{
    m_slowDownLimitRpm = rpm;
    m_slowDownActive = true;
    qDebug() << "[DGU] 故障降速限制激活:" << rpm << "rpm";
}

void DguController::setChiefEngineerLimit(int rpm)
{
    m_chiefEngineerLimitRpm = rpm;
    m_chiefEngineerLimitActive = true;
    qDebug() << "[DGU] 轮机长限制激活:" << rpm << "rpm";
}

void DguController::setManualLimit(int rpm)
{
    m_manualLimitRpm = rpm;
    m_manualLimitActive = true;
    qDebug() << "[DGU] 手动限制激活:" << rpm << "rpm";
}

void DguController::clearAllLimits()
{
    m_slowDownActive = false;
    m_chiefEngineerLimitActive = false;
    m_manualLimitActive = false;
    m_actuator->clearFuelLimit();
    qDebug() << "[DGU] 所有燃油限制已清除";
}

void DguController::emergencyStop()
{
    qDebug() << "[DGU] *** 紧急停车 ***";
    m_pid->reset();
    m_actuator->emergencyFuelCut();
    m_rpmSetpoint = 0;
    m_fuelIndex = 0.0;
}

// ===================== 模式控制 =====================

void DguController::setManualMode(bool manual)
{
    m_pid->setManualMode(manual);
}

void DguController::setManualOutput(double output)
{
    m_pid->setManualOutput(output);
}

// ===================== PID 控制循环 =====================

void DguController::onDataRefresh()
{
    // 临界转速回避
    int adjustedSetpoint = applyCriticalRpmAvoidance(m_rpmSetpoint);

    // 计算综合燃油限制
    double fuelLimit = calculateFuelLimit(adjustedSetpoint);
    if (fuelLimit < 100.0) {
        m_actuator->setFuelLimit(fuelLimit);
    } else {
        m_actuator->clearFuelLimit();
    }

    // PID 计算
    double output = m_pid->compute(
        static_cast<double>(adjustedSetpoint),
        static_cast<double>(m_actualRpm));

    // 输出到执行器
    m_actuator->setFuelIndex(output);

    // 发送燃油数据到 CAN 总线
    sendFuelData();

    // 发送状态
    sendStatus();
}

// ===================== 临界转速回避 =====================

int DguController::applyCriticalRpmAvoidance(int setpoint) const
{
    int critLow  = m_config->criticalRpmLow();
    int critHigh = m_config->criticalRpmHigh();

    // 如果设定值在临界转速区内, 回避到临界区上限以上
    if (setpoint > critLow && setpoint < critHigh) {
        // 选择更接近的一侧跳过
        int distLow  = setpoint - critLow;
        int distHigh = critHigh - setpoint;
        if (distLow <= distHigh) {
            return critLow;  // 降到临界区下限
        } else {
            return critHigh; // 升到临界区上限
        }
    }

    return setpoint;
}

// ===================== 燃油限制计算 =====================

double DguController::calculateFuelLimit(int rpm) const
{
    // 将转速限制转换为燃油指数限制
    // 简化模型: 燃油指数与转速成正比
    // 100% 燃油指数对应 maxRpm
    int maxRpm = m_config->maxRpm();
    if (maxRpm <= 0) return 100.0;

    double baseLimit = 100.0;

    // 故障降速限制 (最高优先级)
    if (m_slowDownActive) {
        double limit = (static_cast<double>(m_slowDownLimitRpm) / maxRpm) * 100.0;
        if (limit < baseLimit) baseLimit = limit;
    }

    // 轮机长限制
    if (m_chiefEngineerLimitActive) {
        double limit = (static_cast<double>(m_chiefEngineerLimitRpm) / maxRpm) * 100.0;
        if (limit < baseLimit) baseLimit = limit;
    }

    // 手动限制
    if (m_manualLimitActive) {
        double limit = (static_cast<double>(m_manualLimitRpm) / maxRpm) * 100.0;
        if (limit < baseLimit) baseLimit = limit;
    }

    return baseLimit;
}

// ===================== 内部槽 =====================

void DguController::onPidOutputChanged(double output)
{
    m_fuelIndex = output;
}

void DguController::onFuelIndexChanged(double index)
{
    m_fuelIndex = index;
}

// ===================== CAN 发送 =====================

void DguController::sendFuelData()
{
    CanMsgFuel msg;
    std::memset(&msg, 0, sizeof(msg));
    msg.fuelIndex = static_cast<int16_t>(m_fuelIndex);
    msg.fuelRack = static_cast<int16_t>(m_actuator->rackPosition());
    msg.fuelLimitActive = m_actuator->fuelLimitActive() ? 1 : 0;

    CanFrame frame;
    frame.from(msg);
    frame.id = CanFrame::makeCanId(CAN_FUNC_FUEL_DATA, NODE_DGU,
                                    NODE_BROADCAST);
    sendCanFrame(frame);
}
