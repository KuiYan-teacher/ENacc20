/*
 * @file rpmu_controller.cpp
 * @brief 转速检测控制器实现
 *
 * 转速检测DPU的核心控制器实现
 * 负责初始化各子系统、处理CAN消息、转速采集和发送
 */
#include "rpmu_controller.h"
#include "rpm_calculator.h"
#include "../io/rpm_sensor.h"
#include "../config/rpmu_config.h"

#include <QDebug>
#include <QCoreApplication>

// ============================================================
// 构造/析构
// ============================================================

RpmuController::RpmuController(QObject *parent)
    : DpuBase(NODE_RPMU1, QStringLiteral("RPMU"), parent)
    , m_rpmCalculator(new RpmCalculator(this))
    , m_rpmSensor(new RpmSensor(this))
    , m_config(new RpmuConfig("rpmu_config.ini", this))
    , m_rpmSampleTimer(new QTimer(this))
    , m_actualNodeId(NODE_RPMU1)
{
}

RpmuController::~RpmuController()
{
    if (m_rpmSampleTimer->isActive()) {
        m_rpmSampleTimer->stop();
    }
}

// ============================================================
// 初始化
// ============================================================

bool RpmuController::initialize()
{
    return initialize("rpmu_config.ini");
}

bool RpmuController::initialize(const QString &configPath)
{
    qDebug() << "[RPMU] 初始化转速检测单元...";

    // 1. 加载配置
    m_config = new RpmuConfig(configPath, this);
    if (!m_config->load()) {
        qWarning() << "[RPMU] 配置加载失败, 使用默认值";
        m_config->setDefaults();
    }

    // 2. 确定实际节点ID
    m_actualNodeId = m_config->nodeId();
    m_nodeId = m_actualNodeId;
    if (m_actualNodeId == NODE_RPMU1) {
        m_nodeName = QStringLiteral("RPMU-1");
    } else {
        m_nodeName = QStringLiteral("RPMU-2");
    }

    // 3. 初始化转速传感器
    if (!m_rpmSensor->initialize(m_config->pulsesPerRev(),
                                    m_config->directionDetect())) {
        qWarning() << "[RPMU] 转速传感器初始化失败";
    }

    // 4. 初始化转速计算模块
    m_rpmCalculator->initialize(m_config->pulsesPerRev(),
                                 m_config->samplePeriod(),
                                 m_config->filterAlpha());
    m_rpmCalculator->setSuddenChangeThreshold(m_config->suddenChangeThreshold());

    // 5. 连接内部信号
    connectInternalSignals();

    // 6. 初始化CAN接口
    if (m_canInterface) {
        qDebug() << "[RPMU] CAN接口已就绪";
    } else {
        qDebug() << "[RPMU] CAN接口未设置 (开发模式)";
    }

    // 7. 启动心跳定时器
    startHeartbeat(m_config->heartbeatInterval());

    // 8. 启动转速采样定时器
    m_rpmSampleTimer->start(m_config->samplePeriod());

    // 9. 启动数据刷新定时器 (周期性发送转速数据)
    m_dataRefreshTimer->start(m_config->rpmDataInterval());

    // 10. 设置节点状态为激活
    setNodeState(DPU_ACTIVE);

    qDebug() << "[RPMU] 初始化完成:"
             << "节点ID=" << static_cast<int>(getNodeId())
             << "名称=" << m_nodeName
             << "类型=" << m_config->nodeType()
             << "每转脉冲=" << m_config->pulsesPerRev()
             << "采样周期=" << m_config->samplePeriod() << "ms"
             << "滤波系数=" << m_config->filterAlpha();

    return true;
}

// ============================================================
// DpuBase 接口实现
// ============================================================

DpuNodeId RpmuController::getNodeId() const
{
    return m_actualNodeId;
}

void RpmuController::processCanFrame(const CanFrame &frame)
{
    DpuNodeId srcNode = frame.sourceNode();
    DpuNodeId dstNode = frame.targetNode();
    CanFunctionType func = frame.funcType();

    // 只处理目标为本节点或广播的消息
    if (dstNode != m_actualNodeId && dstNode != NODE_BROADCAST) {
        return;
    }

    qDebug() << "[RPMU] RX:" << frame.toString();

    switch (func) {
    case CAN_FUNC_COMMAND: {
        // 接收控制命令 (来自ACP/DGU)
        if (frame.dlc >= 1) {
            uint8_t cmdType = frame.data[0];
            switch (static_cast<EngineCommandType>(cmdType)) {
            case CMD_SET_RPM: {
                // 设置目标转速 (用于测试/校准)
                if (frame.dlc >= 3) {
                    int16_t targetRpm = static_cast<int16_t>(
                        (static_cast<uint16_t>(frame.data[1]) << 8)
                        | frame.data[2]);
                    m_rpmSensor->setSimulatedRpm(targetRpm);
                    qDebug() << "[RPMU] 收到设定转速命令:" << targetRpm;
                }
                break;
            }
            default:
                break;
            }
        }
        break;
    }

    case CAN_FUNC_HEARTBEAT: {
        // 心跳数据 (来自其他节点)
        qDebug() << "[RPMU] 心跳来自" << dpuNodeName(srcNode);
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

void RpmuController::onDataRefresh()
{
    // 周期性发送转速数据到CAN总线
    sendRpmData();

    // 周期性发送本节点状态
    sendStatus();
}

void RpmuController::onRpmSampleTick()
{
    // 更新传感器数据
    m_rpmSensor->updateSensorData();

    // 获取传感器数据并送入计算模块
    RpmSensorData sensorData = m_rpmSensor->currentData();
    m_rpmCalculator->processPulseCount(sensorData.pulseCount,
                                        sensorData.direction);
}

// ============================================================
// 内部信号连接
// ============================================================

void RpmuController::connectInternalSignals()
{
    // 转速采样定时器
    connect(m_rpmSampleTimer, &QTimer::timeout,
            this, &RpmuController::onRpmSampleTick);

    // 转速更新 -> 触发数据更新信号
    connect(m_rpmCalculator, &RpmCalculator::rpmUpdated,
            this, [this](int rpm, int direction) {
        Q_UNUSED(rpm)
        Q_UNUSED(direction)
        emit dataUpdated();
    });

    // 转速突变 -> 发送报警
    connect(m_rpmCalculator, &RpmCalculator::suddenChangeDetected,
            this, [this](int oldRpm, int newRpm) {
        qWarning() << "[RPMU] 转速突变! 旧:" << oldRpm << "新:" << newRpm;

        // 发送转速突变报警
        CanMsgAlarm alarmMsg;
        std::memset(&alarmMsg, 0, sizeof(alarmMsg));
        alarmMsg.alarmId = 0x0201;  ///< RPMU转速突变报警ID
        alarmMsg.alarmType = static_cast<uint8_t>(ALARM_WARNING);
        alarmMsg.alarmState = 1;    ///< 激活
        alarmMsg.cancellable = 0;   ///< 不可取消

        CanFrame frame;
        frame.from(alarmMsg);
        frame.id = CanFrame::makeCanId(CAN_FUNC_ALARM_DATA,
                                        m_actualNodeId, NODE_BROADCAST);
        sendCanFrame(frame);
    });

    // 传感器故障
    connect(m_rpmSensor, &RpmSensor::sensorFault,
            this, [this](const QString &desc) {
        qWarning() << "[RPMU] 传感器故障:" << desc;
        setNodeState(DPU_FAULT);
    });
}

// ============================================================
// CAN消息发送
// ============================================================

void RpmuController::sendRpmData()
{
    RpmCalcResult result = m_rpmCalculator->result();

    // 构造转速数据消息
    CanMsgRpm rpmMsg;
    std::memset(&rpmMsg, 0, sizeof(rpmMsg));
    rpmMsg.currentRpm  = static_cast<int16_t>(result.filteredRpm);
    rpmMsg.setpointRpm = 0;  ///< 设定转速由ACP/DGU发送, RPMU不设置
    rpmMsg.direction   = static_cast<uint8_t>(
        result.direction > 0 ? 1 : (result.direction < 0 ? 2 : 0));
    rpmMsg.status      = result.valid ? 1 : 0;

    CanFrame frame;
    frame.from(rpmMsg);
    frame.id = CanFrame::makeCanId(CAN_FUNC_RPM_DATA,
                                    m_actualNodeId, NODE_BROADCAST);
    sendCanFrame(frame);

    qDebug() << "[RPMU] 发送转速数据: RPM=" << result.filteredRpm
             << "方向=" << static_cast<int>(rpmMsg.direction)
             << "有效=" << (result.valid ? "是" : "否");
}
