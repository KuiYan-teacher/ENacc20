#include "dpu_base.h"
#include <QDebug>

// ============================================================
// ACC20 DPU 节点抽象基类实现
// ============================================================

DpuBase::DpuBase(DpuNodeId nodeId, const QString &nodeName, QObject *parent)
    : QObject(parent)
    , m_nodeId(nodeId)
    , m_nodeName(nodeName)
    , m_canInterface(nullptr)
    , m_heartbeatTimer(new QTimer(this))
    , m_dataRefreshTimer(new QTimer(this))
    , m_nodeState(DPU_NOT_READY)
    , m_fwMajor(1)
    , m_fwMinor(0)
    , m_heartbeatCounter(0)
{
    // 心跳定时器
    connect(m_heartbeatTimer, &QTimer::timeout,
            this, &DpuBase::onHeartbeatTick);

    // 数据刷新定时器
    connect(m_dataRefreshTimer, &QTimer::timeout,
            this, &DpuBase::onDataRefresh);
}

DpuBase::~DpuBase()
{
    stopHeartbeat();
    if (m_dataRefreshTimer->isActive()) {
        m_dataRefreshTimer->stop();
    }
}

DpuNodeId DpuBase::getNodeId() const
{
    return m_nodeId;
}

QString DpuBase::getNodeName() const
{
    return m_nodeName;
}

void DpuBase::setCanInterface(CanInterface *canIf)
{
    m_canInterface = canIf;
}

void DpuBase::setNodeState(DpuNodeState state)
{
    if (m_nodeState != state) {
        qDebug() << "[" << m_nodeName << "] 状态变化:"
                 << dpuStateString(m_nodeState) << "->"
                 << dpuStateString(state);
        m_nodeState = state;
        emit nodeStateChanged(m_nodeId, m_nodeState);
    }
}

void DpuBase::sendCanFrame(CanFunctionType func, DpuNodeId dst,
                            const QByteArray &data, uint8_t sub)
{
    if (!m_canInterface) {
        qWarning() << "[" << m_nodeName << "] CAN 接口未设置, 无法发送帧";
        return;
    }

    CanFrame frame;
    frame.id = CanFrame::makeCanId(func, m_nodeId, dst, sub);
    frame.dlc = static_cast<uint8_t>(qMin(data.size(), 8));
    std::memset(frame.data, 0, 8);
    std::memcpy(frame.data, data.constData(), frame.dlc);

    m_canInterface->sendFrame(frame);
}

void DpuBase::sendCanFrame(const CanFrame &frame)
{
    if (!m_canInterface) {
        qWarning() << "[" << m_nodeName << "] CAN 接口未设置, 无法发送帧";
        return;
    }
    m_canInterface->sendFrame(frame);
}

void DpuBase::startHeartbeat(int intervalMs)
{
    if (!m_heartbeatTimer->isActive()) {
        if (intervalMs != 100) {
            qWarning() << "[" << m_nodeName
                       << "] 心跳周期按系统设计固定为 100 ms，忽略配置值"
                       << intervalMs;
            intervalMs = 100;
        }
        m_heartbeatCounter = 0;
        m_heartbeatTimer->start(intervalMs);
        qDebug() << "[" << m_nodeName << "] 心跳已启动, 间隔"
                 << intervalMs << "ms";
    }
}

void DpuBase::stopHeartbeat()
{
    if (m_heartbeatTimer->isActive()) {
        m_heartbeatTimer->stop();
        qDebug() << "[" << m_nodeName << "] 心跳已停止";
    }
}

void DpuBase::sendStatus()
{
    CanMsgStatus statusMsg;
    std::memset(&statusMsg, 0, sizeof(statusMsg));
    statusMsg.nodeState = static_cast<uint8_t>(m_nodeState);
    statusMsg.canAState = static_cast<uint8_t>(
        m_canInterface ? m_canInterface->channelState(0) : CAN_BUS_OFFLINE);
    statusMsg.canBState = static_cast<uint8_t>(
        m_canInterface ? m_canInterface->channelState(1) : CAN_BUS_OFFLINE);
    statusMsg.firmwareMajor = m_fwMajor;
    statusMsg.firmwareMinor = m_fwMinor;

    CanFrame frame;
    frame.from(statusMsg);
    frame.id = CanFrame::makeCanId(CAN_FUNC_STATUS_DATA, m_nodeId,
                                    NODE_BROADCAST);
    sendCanFrame(frame);
}

void DpuBase::onHeartbeatTick()
{
    // 发送心跳消息
    CanMsgHeartbeat hb;
    std::memset(&hb, 0, sizeof(hb));
    hb.nodeId = static_cast<uint8_t>(m_nodeId);
    hb.canAStatus = static_cast<uint8_t>(
        m_canInterface ? m_canInterface->channelState(0) : CAN_BUS_OFFLINE);
    hb.canBStatus = static_cast<uint8_t>(
        m_canInterface ? m_canInterface->channelState(1) : CAN_BUS_OFFLINE);
    hb.uptime = m_heartbeatCounter;

    CanFrame frame;
    frame.from(hb);
    frame.id = CanFrame::makeCanId(CAN_FUNC_HEARTBEAT, m_nodeId,
                                    NODE_BROADCAST);
    sendCanFrame(frame);

    // 序号循环递增
    m_heartbeatCounter = (m_heartbeatCounter + 1) % 26;
}

void DpuBase::onDataRefresh()
{
    // 默认空实现, 子类按需重写
    // 典型用途: 周期性发送传感器数据、状态信息等
}
