/*
 * @file dpu_node_simulator.cpp
 * @brief DPU节点模拟器基类实现
 *
 * 为每个DPU节点提供模拟实现
 */
#include "dpu_node_simulator.h"
#include "can_bus_simulator.h"

#include <QDebug>

// ============================================================
// 构造/析构
// ============================================================

DpuNodeSimulator::DpuNodeSimulator(DpuNodeId nodeId, QObject *parent)
    : QObject(parent)
    , m_canBus(nullptr)
    , m_heartbeatTimer(new QTimer(this))
{
    m_state.nodeId = nodeId;
    m_state.nodeState = DPU_NOT_READY;
    m_state.initialized = false;
    m_state.uptime = 0;
    m_state.heartbeatCount = 0;

    // 心跳定时器
    connect(m_heartbeatTimer, &QTimer::timeout, this, [this]() {
        // 发送心跳帧
        CanMsgHeartbeat hb;
        std::memset(&hb, 0, sizeof(hb));
        hb.nodeId = static_cast<uint8_t>(m_state.nodeId);
        hb.canAStatus = static_cast<uint8_t>(CAN_BUS_ACTIVE);
        hb.canBStatus = static_cast<uint8_t>(CAN_BUS_ACTIVE);
        hb.uptime = static_cast<uint8_t>(m_state.heartbeatCount % 26);

        CanFrame frame;
        frame.from(hb);
        frame.id = CanFrame::makeCanId(CAN_FUNC_HEARTBEAT, m_state.nodeId,
                                        NODE_BROADCAST);
        sendFrame(frame);

        m_state.heartbeatCount++;
        m_state.uptime += 100;
    });
}

DpuNodeSimulator::~DpuNodeSimulator()
{
    if (m_heartbeatTimer->isActive()) {
        m_heartbeatTimer->stop();
    }
}

// ============================================================
// 初始化/重置
// ============================================================

bool DpuNodeSimulator::initialize()
{
    m_state.nodeState = DPU_ACTIVE;
    m_state.initialized = true;
    m_state.uptime = 0;
    m_state.heartbeatCount = 0;

    // 启动心跳 (100ms间隔)
    m_heartbeatTimer->start(100);

    qDebug() << "[" << nodeName() << "] 模拟节点已初始化"
             << "(ID: 0x" << QString::number(static_cast<int>(m_state.nodeId), 16) << ")";
    return true;
}

void DpuNodeSimulator::reset()
{
    if (m_heartbeatTimer->isActive()) {
        m_heartbeatTimer->stop();
    }

    m_state.nodeState = DPU_NOT_READY;
    m_state.initialized = false;
    m_state.uptime = 0;
    m_state.heartbeatCount = 0;

    clearFrameLog();

    qDebug() << "[" << nodeName() << "] 模拟节点已重置";
}

// ============================================================
// CAN通信
// ============================================================

void DpuNodeSimulator::setCanBus(CanBusSimulator *bus)
{
    m_canBus = bus;
    qDebug() << "[" << nodeName() << "] 已连接CAN总线模拟器";
}

void DpuNodeSimulator::sendFrame(const CanFrame &frame)
{
    m_sentFrames.append(frame);
    emit frameSent(frame);

    if (m_canBus) {
        m_canBus->injectFrame(frame);
    } else {
        qWarning() << "[" << nodeName() << "] CAN总线未连接, 无法发送帧";
    }
}

void DpuNodeSimulator::onCanFrameReceived(const CanFrame &frame)
{
    m_receivedFrames.append(frame);
    emit frameReceived(frame);

    // 默认处理: 仅记录
    // 子类可重写以实现特定节点的处理逻辑
}

// ============================================================
// 状态管理
// ============================================================

void DpuNodeSimulator::setNodeState(DpuNodeState state)
{
    if (m_state.nodeState != state) {
        qDebug() << "[" << nodeName() << "] 状态变化:"
                 << dpuStateString(m_state.nodeState) << "->"
                 << dpuStateString(state);
        m_state.nodeState = state;
        emit stateChanged(state);
    }
}

// ============================================================
// 帧记录
// ============================================================

void DpuNodeSimulator::clearFrameLog()
{
    m_sentFrames.clear();
    m_receivedFrames.clear();
}

int DpuNodeSimulator::sentFrameCount(CanFunctionType func) const
{
    int count = 0;
    for (const CanFrame &f : m_sentFrames) {
        if (f.funcType() == func) count++;
    }
    return count;
}

int DpuNodeSimulator::receivedFrameCount(CanFunctionType func) const
{
    int count = 0;
    for (const CanFrame &f : m_receivedFrames) {
        if (f.funcType() == func) count++;
    }
    return count;
}

CanFrame DpuNodeSimulator::lastSentFrame(CanFunctionType func) const
{
    for (int i = m_sentFrames.size() - 1; i >= 0; --i) {
        if (m_sentFrames[i].funcType() == func) {
            return m_sentFrames[i];
        }
    }
    // 返回空帧
    CanFrame empty;
    std::memset(&empty, 0, sizeof(empty));
    return empty;
}
