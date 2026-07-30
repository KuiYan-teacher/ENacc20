/*
 * @file can_bus_simulator.cpp
 * @brief CAN总线模拟器实现
 *
 * 模拟CAN总线环境，实现消息路由和广播
 */
#include "can_bus_simulator.h"
#include "dpu_node_simulator.h"

#include <QDebug>
#include <QDateTime>

// ============================================================
// 构造/析构
// ============================================================

CanBusSimulator::CanBusSimulator(QObject *parent)
    : QObject(parent)
    , m_replayTimer(new QTimer(this))
    , m_replaying(false)
    , m_replayIndex(0)
    , m_replaySpeed(1.0)
    , m_replayStartTime(0)
    , m_totalFramesSent(0)
    , m_totalFramesReceived(0)
    , m_totalErrors(0)
{
    m_elapsedTimer.start();

    connect(m_replayTimer, &QTimer::timeout,
            this, &CanBusSimulator::onReplayTick);

    qDebug() << "[CanBusSimulator] CAN总线模拟器已创建";
}

CanBusSimulator::~CanBusSimulator()
{
    stopReplay();
    qDebug() << "[CanBusSimulator] CAN总线模拟器销毁"
             << "总帧数:" << m_totalFramesSent
             << "错误:" << m_totalErrors;
}

// ============================================================
// 节点管理
// ============================================================

void CanBusSimulator::registerNode(DpuNodeId nodeId, DpuNodeSimulator *simulator)
{
    if (m_nodes.contains(nodeId)) {
        qWarning() << "[CanBusSimulator] 节点已注册:"
                   << dpuNodeName(nodeId);
        return;
    }

    m_nodes[nodeId] = simulator;
    qDebug() << "[CanBusSimulator] 注册节点:"
             << dpuNodeName(nodeId) << "(ID: 0x"
             << QString::number(static_cast<int>(nodeId), 16) << ")"
             << "当前节点总数:" << m_nodes.size();
}

void CanBusSimulator::unregisterNode(DpuNodeId nodeId)
{
    if (m_nodes.remove(nodeId) > 0) {
        qDebug() << "[CanBusSimulator] 注销节点:"
                 << dpuNodeName(nodeId);
    }
}

// ============================================================
// 消息收发
// ============================================================

void CanBusSimulator::injectFrame(const CanFrame &frame, int channel)
{
    m_totalFramesSent++;

    // 记录日志
    CanBusLogEntry entry;
    entry.frame = frame;
    entry.timestamp = QDateTime::currentMSecsSinceEpoch();
    entry.channel = channel;
    entry.sourceName = dpuNodeName(frame.sourceNode());
    entry.targetName = dpuNodeName(frame.targetNode());
    m_logEntries.append(entry);

    // 路由帧
    routeFrame(frame, channel);
}

void CanBusSimulator::sendToNode(const CanFrame &frame, DpuNodeId targetNodeId)
{
    if (m_nodes.contains(targetNodeId)) {
        m_nodes[targetNodeId]->onCanFrameReceived(frame);
        m_totalFramesReceived++;
        emit frameRouted(targetNodeId, frame);
    } else {
        qWarning() << "[CanBusSimulator] 目标节点未注册:"
                   << dpuNodeName(targetNodeId);
        m_totalErrors++;
    }
}

void CanBusSimulator::broadcastFrame(const CanFrame &frame)
{
    for (auto it = m_nodes.constBegin(); it != m_nodes.constEnd(); ++it) {
        // 不回送给发送节点自身 (除非是广播)
        if (it.key() != frame.sourceNode() ||
            frame.targetNode() == NODE_BROADCAST) {
            it.value()->onCanFrameReceived(frame);
            m_totalFramesReceived++;
        }
    }
    emit frameBroadcasted(frame);
}

// ============================================================
// 消息路由
// ============================================================

void CanBusSimulator::routeFrame(const CanFrame &frame, int channel)
{
    Q_UNUSED(channel);

    DpuNodeId target = frame.targetNode();

    if (target == NODE_BROADCAST) {
        // 广播消息 -> 发送给所有节点
        broadcastFrame(frame);
        qDebug() << "[CanBusSimulator] 广播:"
                 << dpuNodeName(frame.sourceNode())
                 << "功能: 0x" << QString::number(static_cast<int>(frame.funcType()), 16);
    } else if (m_nodes.contains(target)) {
        // 单播消息 -> 发送给目标节点
        sendToNode(frame, target);
        qDebug() << "[CanBusSimulator] 路由:"
                 << dpuNodeName(frame.sourceNode())
                 << "->" << dpuNodeName(target)
                 << "功能: 0x" << QString::number(static_cast<int>(frame.funcType()), 16);
    } else {
        // 目标节点未注册
        qWarning() << "[CanBusSimulator] 目标节点未注册:"
                   << dpuNodeName(target) << "(ID: 0x"
                   << QString::number(static_cast<int>(target), 16) << ")";
        m_totalErrors++;
    }
}

// ============================================================
// 消息记录
// ============================================================

void CanBusSimulator::clearLog()
{
    m_logEntries.clear();
    qDebug() << "[CanBusSimulator] 消息日志已清空";
}

const CanBusLogEntry &CanBusSimulator::logEntry(int index) const
{
    Q_ASSERT(index >= 0 && index < m_logEntries.size());
    return m_logEntries[index];
}

// ============================================================
// 回放
// ============================================================

void CanBusSimulator::startReplay(double speed)
{
    if (m_logEntries.isEmpty()) {
        qWarning() << "[CanBusSimulator] 无消息可回放";
        return;
    }

    m_replaying = true;
    m_replayIndex = 0;
    m_replaySpeed = speed;
    m_replayStartTime = m_logEntries[0].timestamp;

    // 计算回放间隔 (根据消息时间间隔和速度倍率)
    if (m_logEntries.size() > 1) {
        int64_t interval = m_logEntries[1].timestamp - m_logEntries[0].timestamp;
        interval = qMax<int64_t>(1, static_cast<int64_t>(interval / speed));
        m_replayTimer->start(static_cast<int>(qMin<int64_t>(interval, 1000)));
    } else {
        m_replayTimer->start(10);
    }

    qDebug() << "[CanBusSimulator] 开始回放"
             << m_logEntries.size() << "条消息"
             << "速度:" << speed << "x";
}

void CanBusSimulator::stopReplay()
{
    if (m_replaying) {
        m_replayTimer->stop();
        m_replaying = false;
        qDebug() << "[CanBusSimulator] 回放已停止"
                 << "已回放:" << m_replayIndex << "条";
    }
}

void CanBusSimulator::onReplayTick()
{
    if (m_replayIndex >= m_logEntries.size()) {
        stopReplay();
        emit replayFinished();
        return;
    }

    // 重新注入当前帧
    const CanBusLogEntry &entry = m_logEntries[m_replayIndex];
    routeFrame(entry.frame, entry.channel);

    m_replayIndex++;

    // 调整回放间隔
    if (m_replayIndex < m_logEntries.size()) {
        int64_t interval = m_logEntries[m_replayIndex].timestamp -
                           entry.timestamp;
        interval = qMax<int64_t>(1, static_cast<int64_t>(interval / m_replaySpeed));
        m_replayTimer->setInterval(static_cast<int>(qMin<int64_t>(interval, 1000)));
    }
}
