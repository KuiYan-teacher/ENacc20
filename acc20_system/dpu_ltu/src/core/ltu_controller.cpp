/*
 * @file ltu_controller.cpp
 * @brief 车钟控制器实现
 *
 * 车钟DPU的核心控制器实现
 * 负责初始化编码器、处理CAN消息、周期性发送车钟数据
 */
#include "ltu_controller.h"
#include "../io/lever_encoder.h"
#include "../config/ltu_config.h"

#include <QDebug>
#include <cstring>

// ============================================================
// 构造/析构
// ============================================================

LtuController::LtuController(DpuNodeId nodeId, const LtuConfig &config,
                               QObject *parent)
    : DpuBase(nodeId,
              (nodeId == NODE_LTU2) ? QStringLiteral("LTU-2") : QStringLiteral("LTU"),
              parent)
    , m_config(config)
    , m_encoder(nullptr)
    , m_leverPosition(0)
    , m_currentGear(TG_STOP)
    , m_auxState(AUX_SBE)
    , m_inCommand(false)
    , m_emergencyStopPressed(false)
    , m_wrongWayIndicatorOn(false)
    , m_hysteresis(3)
{
}

LtuController::~LtuController()
{
}

// ============================================================
// 初始化
// ============================================================

bool LtuController::initialize()
{
    qDebug() << "[" << m_nodeName << "] 初始化车钟DPU..."
             << "节点ID: 0x" << QString::number(static_cast<int>(m_nodeId), 16);

    // 1. 创建手柄编码器
    m_encoder = new LeverEncoder(m_config, this);

#ifdef ACC20_NO_HARDWARE
    qDebug() << "[" << m_nodeName << "] 无硬件模式: 编码器使用模拟数据";
#else
    qDebug() << "[" << m_nodeName << "] 硬件模式: 初始化编码器硬件接口";
    if (!m_encoder->initialize()) {
        qWarning() << "[" << m_nodeName << "] 编码器硬件初始化失败, 使用模拟模式";
    }
#endif

    // 2. 设置滞回阈值
    m_hysteresis = m_config.hysteresis();

    // 3. 创建CAN接口 (桩模式或真实硬件)
#ifndef ACC20_NO_CAN_HARDWARE
    CanInterface *canIf = new CanInterface(m_nodeId, this);
    canIf->initialize(m_config.can0Interface(),
                      m_config.can1Interface(),
                      m_config.canBaudRate());
    setCanInterface(canIf);
    connect(canIf, &CanInterface::frameReceived,
            this, &LtuController::processCanFrame);
#else
    qDebug() << "[" << m_nodeName << "] CAN桩模式: 不连接真实CAN总线";
#endif

    // 4. 启动心跳定时器
    startHeartbeat(m_config.heartbeatIntervalMs());

    // 5. 启动数据刷新定时器 (车钟数据发送周期)
    m_dataRefreshTimer->start(m_config.telegraphIntervalMs());

    // 6. 设置初始状态
    setNodeState(DPU_ACTIVE);

    // 7. 连接信号
    connectSignals();

    qDebug() << "[" << m_nodeName << "] 初始化完成"
             << "发送周期:" << m_config.telegraphIntervalMs() << "ms"
             << "滞回阈值:" << m_hysteresis << "rpm";

    return true;
}

// ============================================================
// DpuBase 接口实现
// ============================================================

DpuNodeId LtuController::getNodeId() const
{
    return m_nodeId;
}

void LtuController::processCanFrame(const CanFrame &frame)
{
    // 只处理目标为本节点或广播的消息
    DpuNodeId dst = frame.targetNode();
    if (dst != m_nodeId && dst != NODE_BROADCAST) {
        return;
    }

    CanFunctionType func = frame.funcType();

    switch (func) {
    case CAN_FUNC_STATUS_DATA:
        // 处理其他节点的状态数据
        qDebug() << "[" << m_nodeName << "] 收到状态数据:"
                 << dpuNodeName(frame.sourceNode());
        break;

    case CAN_FUNC_TRANSFER_REQ:
        // 处理控制权切换请求
        handleCommandState(frame);
        break;

    case CAN_FUNC_ENGINE_CMD:
        // 处理主机控制命令 (可能包含WRONG WAY指示)
        handleWrongWay(frame);
        break;

    case CAN_FUNC_HEARTBEAT:
        // 心跳消息仅记录
        break;

    default:
        break;
    }
}

// ============================================================
// 数据刷新 — 周期性发送车钟数据
// ============================================================

void LtuController::onDataRefresh()
{
    // 1. 从编码器读取手柄位置
    readLeverPosition();

    // 2. 发送车钟数据到CAN总线
    sendTelegraphData();

    // 3. 检查应急停车按钮
    if (m_emergencyStopPressed) {
        sendEmergencyStop();
    }
}

// ============================================================
// 手柄位置读取与挡位转换
// ============================================================

void LtuController::readLeverPosition()
{
    int newPosition = m_encoder->readPosition();

    // 检查位置是否变化 (考虑滞回)
    if (qAbs(newPosition - m_leverPosition) > m_hysteresis) {
        m_leverPosition = newPosition;

        // 限制范围
        m_leverPosition = qBound(-120, m_leverPosition, 120);

        // 转换为挡位
        TelegraphGear newGear = positionToGear(m_leverPosition);

        if (newGear != m_currentGear) {
            m_currentGear = newGear;
            qDebug() << "[" << m_nodeName << "] 挡位变化:"
                     << gearNameCN(m_currentGear)
                     << "(" << gearNameShort(m_currentGear) << ")"
                     << "位置:" << m_leverPosition << "rpm";
        }

        emit leverPositionChanged(m_leverPosition, m_currentGear);
    }
}

TelegraphGear LtuController::positionToGear(int position)
{
    // 11挡位对应转速范围 (带滞回)
    // 正车: 0(NavFull)~4(D.Slow), 停车: 5(Stop), 倒车: 6(D.Slow)~10(E.Astern)
    //
    // 挡位标称转速:
    //   0: +120  1: +96  2: +72  3: +48  4: +24
    //   5: 0
    //   6: -24   7: -48  8: -72  9: -96  10: -120
    //
    // 每挡间距24rpm, 挡位边界在相邻标称值中间 (±12rpm)

    if (position > 108) return TG_NAV_FULL;         // > 108
    if (position > 84)  return TG_FULL_AHEAD;       // 84~108
    if (position > 60)  return TG_HALF_AHEAD;       // 60~84
    if (position > 36)  return TG_SLOW_AHEAD;        // 36~60
    if (position > 12)  return TG_DEAD_SLOW_AHEAD;  // 12~36
    if (position >= -12) return TG_STOP;             // -12~12
    if (position >= -36) return TG_DEAD_SLOW_ASTERN; // -36~-12
    if (position >= -60) return TG_SLOW_ASTERN;      // -60~-36
    if (position >= -84) return TG_HALF_ASTERN;      // -84~-60
    if (position >= -108) return TG_FULL_ASTERN;     // -108~-84
    return TG_EMERG_ASTERN;                          // < -108
}

// ============================================================
// CAN消息发送
// ============================================================

void LtuController::sendTelegraphData()
{
    CanMsgTelegraph msg;
    std::memset(&msg, 0, sizeof(msg));
    msg.leverPosition = static_cast<int16_t>(m_leverPosition);
    msg.gear          = static_cast<uint8_t>(m_currentGear);
    msg.auxState      = static_cast<uint8_t>(m_auxState);
    msg.inCommand     = m_inCommand ? 1 : 0;

    CanFrame frame;
    frame.from(msg);
    frame.id = CanFrame::makeCanId(CAN_FUNC_TELEGRAPH, m_nodeId,
                                    NODE_BROADCAST);

    sendCanFrame(frame);

    qDebug() << "[" << m_nodeName << "] TX 车钟数据:"
             << "位置=" << m_leverPosition << "rpm"
             << "挡位=" << gearNameShort(m_currentGear)
             << "辅车钟=" << (m_auxState == AUX_NAV ? "NAV" :
                              m_auxState == AUX_SBE ? "SBE" : "FWE")
             << "控制权=" << (m_inCommand ? "是" : "否");
}

void LtuController::sendEmergencyStop()
{
    CanMsgEngineCmd cmd;
    std::memset(&cmd, 0, sizeof(cmd));
    cmd.commandType = static_cast<uint8_t>(CMD_ESTOP);
    cmd.targetRpm   = 0;

    CanFrame frame;
    frame.from(cmd);
    frame.id = CanFrame::makeCanId(CAN_FUNC_ENGINE_CMD, m_nodeId,
                                    NODE_BROADCAST);

    sendCanFrame(frame);

    qDebug() << "[" << m_nodeName << "] TX 应急停车!";
}

// ============================================================
// CAN消息处理
// ============================================================

void LtuController::handleCommandState(const CanFrame &frame)
{
    if (frame.dlc < 8) return;

    const CanMsgTransferReq &msg = frame.as<CanMsgTransferReq>();

    // 检查控制权切换是否涉及本节点
    ControlPosition toPos = static_cast<ControlPosition>(msg.toPosition);
    ControlPosition fromPos = static_cast<ControlPosition>(msg.fromPosition);

    // 根据控制位置判断本LTU是否获得控制权
    // 驾驶台控制时, LTU具有控制权
    bool newCommand = (toPos == CONTROL_BRIDGE);

    if (newCommand != m_inCommand) {
        m_inCommand = newCommand;
        qDebug() << "[" << m_nodeName << "] 控制权状态变化:"
                 << (m_inCommand ? "获得控制权" : "失去控制权")
                 << "从:" << controlPositionCN(fromPos)
                 << "到:" << controlPositionCN(toPos);
        emit commandStateChanged(m_inCommand);
    }
}

void LtuController::handleWrongWay(const CanFrame &frame)
{
    if (frame.dlc < 8) return;

    const CanMsgEngineCmd &cmd = frame.as<CanMsgEngineCmd>();

    // WRONG WAY指示: 当主机实际转向与车钟命令方向不一致时
    // 由ESU或MEI发送指示命令
    if (cmd.commandType == static_cast<uint8_t>(CMD_ESTOP)) {
        // 应急停车时关闭WRONG WAY指示
        if (m_wrongWayIndicatorOn) {
            m_wrongWayIndicatorOn = false;
            emit wrongWayIndicatorChanged(false);
        }
    }
}

// ============================================================
// 测试/模拟接口
// ============================================================

void LtuController::setLeverPosition(int position)
{
    m_leverPosition = qBound(-120, position, 120);
    TelegraphGear newGear = positionToGear(m_leverPosition);

    if (newGear != m_currentGear) {
        m_currentGear = newGear;
        qDebug() << "[" << m_nodeName << "] [模拟] 挡位变化:"
                 << gearNameCN(m_currentGear)
                 << "位置:" << m_leverPosition << "rpm";
    }

    emit leverPositionChanged(m_leverPosition, m_currentGear);
}

void LtuController::setAuxState(AuxTelegraphState state)
{
    if (m_auxState != state) {
        m_auxState = state;
        qDebug() << "[" << m_nodeName << "] 辅车钟状态:"
                 << (state == AUX_NAV ? "定速航行" :
                     state == AUX_SBE ? "备车" : "完车");
        emit auxStateChanged(m_auxState);
    }
}

void LtuController::triggerEmergencyStop()
{
    m_emergencyStopPressed = true;
    qDebug() << "[" << m_nodeName << "] 应急停车按钮触发!";
    emit emergencyStopTriggered();
    sendEmergencyStop();
}

void LtuController::setInCommand(bool inCommand)
{
    if (m_inCommand != inCommand) {
        m_inCommand = inCommand;
        qDebug() << "[" << m_nodeName << "] 控制权状态:"
                 << (inCommand ? "获得控制权" : "失去控制权");
        emit commandStateChanged(m_inCommand);
    }
}

// ============================================================
// 信号连接
// ============================================================

void LtuController::connectSignals()
{
    // 编码器位置变化信号
    connect(m_encoder, &LeverEncoder::positionChanged,
            this, [this](int pos) {
        setLeverPosition(pos);
    });

    // 编码器应急停车信号
    connect(m_encoder, &LeverEncoder::emergencyStopTriggered,
            this, &LtuController::triggerEmergencyStop);
}
