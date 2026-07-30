#include "can_interface.h"
#include "canbus_stub.h"

#include <QDateTime>
#include <QDebug>

#ifndef ACC20_NO_CAN_HARDWARE
#include <QCanBus>
#endif

// ============================================================
// ACC20 CAN 双冗余通信接口实现
// ============================================================

CanInterface::CanInterface(DpuNodeId localNodeId, QObject *parent)
    : QObject(parent)
    , m_localNodeId(localNodeId)
#ifndef ACC20_NO_CAN_HARDWARE
    , m_can0(nullptr)
    , m_can1(nullptr)
#endif
    , m_heartbeatTimer(new QTimer(this))
    , m_can0Healthy(false)
    , m_can1Healthy(false)
    , m_activeChannel(-1)
    , m_baudRate(250000)
{
    connect(m_heartbeatTimer, &QTimer::timeout,
            this, &CanInterface::onHeartbeatTick);
}

CanInterface::~CanInterface()
{
    stopHeartbeat();

#ifndef ACC20_NO_CAN_HARDWARE
    if (m_can0) {
        m_can0->disconnectDevice();
        delete m_can0;
        m_can0 = nullptr;
    }
    if (m_can1) {
        m_can1->disconnectDevice();
        delete m_can1;
        m_can1 = nullptr;
    }
#endif
}

bool CanInterface::initialize(const QString &can0Name,
                                const QString &can1Name,
                                int baudRate)
{
    qDebug() << "[CAN] 初始化双冗余 CAN 接口..."
             << "本节点:" << dpuNodeName(m_localNodeId)
             << "波特率:" << baudRate;

    if (can0Name.isEmpty() || can1Name.isEmpty() || can0Name == can1Name) {
        emit canError(QStringLiteral("CAN-A/CAN-B 接口必须非空且互不相同"));
        return false;
    }
    if (baudRate != 250000) {
        emit canError(QStringLiteral("ACC20 CAN 波特率必须为 250000 bps"));
        return false;
    }
    m_baudRate = baudRate;

#ifndef ACC20_NO_CAN_HARDWARE
    // 创建 CAN 设备 (使用 socketcan 后端)
    m_can0 = QCanBus::instance()->createDevice("socketcan", can0Name);
    m_can1 = QCanBus::instance()->createDevice("socketcan", can1Name);

    if (!m_can0 && !m_can1) {
        emit canError("无法创建 CAN 设备, 请检查 QtSerialBus 模块");
        return false;
    }
#endif

    // 连接 CAN0 (主总线)
    if (connectCanDevice(can0Name, 0)) {
        m_can0Healthy = true;
        m_can0LastRecv.start();
    } else {
        qWarning() << "[CAN] CAN0 (" << can0Name << ") 连接失败";
        m_can0Healthy = false;
    }

    // 连接 CAN1 (冗余总线)
    if (connectCanDevice(can1Name, 1)) {
        m_can1Healthy = true;
        m_can1LastRecv.start();
    } else {
        qWarning() << "[CAN] CAN1 (" << can1Name << ") 连接失败";
        m_can1Healthy = false;
    }

    // 确定初始活动通道 (优先 CAN0)
    if (m_can0Healthy) {
        switchToChannel(0);
    } else if (m_can1Healthy) {
        switchToChannel(1);
    }

    qDebug() << "[CAN] 初始化完成: CAN0=" << m_can0Healthy
             << "CAN1=" << m_can1Healthy
             << "活动通道=" << m_activeChannel;

    startHeartbeat();
    return isConnected();
}

bool CanInterface::connectCanDevice(const QString &interfaceName, int channel)
{
    Q_UNUSED(interfaceName)

#ifndef ACC20_NO_CAN_HARDWARE
    QCanBusDevice *device = (channel == 0) ? m_can0 : m_can1;
    if (!device) {
        qWarning() << "[CAN]" << interfaceName << "设备指针为空";
        return false;
    }

    // 设置波特率 250Kbps (AC C20 标准值)
    // 注意: WSL vcan 可能不支持波特率设置，此处记录警告但继续尝试连接
    device->setConfigurationParameter(QCanBusDevice::BitRateKey, m_baudRate);
    qWarning() << "[CAN]" << interfaceName << "尝试设置波特率 (忽略结果)";

    if (!device->connectDevice()) {
        qWarning() << "[CAN]" << interfaceName << "连接失败:"
                   << device->errorString();
        return false;
    }

    // 连接接收信号
    connect(device, &QCanBusDevice::framesReceived, this,
            channel == 0 ? &CanInterface::onCan0FramesReceived
                         : &CanInterface::onCan1FramesReceived);

    // 连接错误信号
    connect(device, &QCanBusDevice::errorOccurred, this,
            channel == 0 ? &CanInterface::onCan0Error
                         : &CanInterface::onCan1Error);

    qDebug() << "[CAN]" << interfaceName << "连接成功";
    return true;
#else
    // 桩模式: 模拟连接成功
    qDebug() << "[CAN-Stub]" << interfaceName << "模拟连接成功";
    return true;
#endif
}

void CanInterface::sendFrame(const CanFrame &frame)
{
    if (!validateFrame(frame)) {
        emit canError(QStringLiteral("拒绝发送非法 CAN 帧"));
        return;
    }
    writeToChannel(0, frame);
    writeToChannel(1, frame);
}

void CanInterface::sendFrame(CanFunctionType func, DpuNodeId src,
                               DpuNodeId dst, const QByteArray &data,
                               uint8_t sub)
{
    CanFrame frame;
    frame.id = CanFrame::makeCanId(func, src, dst, sub);
    frame.dlc = static_cast<uint8_t>(qMin(data.size(), 8));
    std::memset(frame.data, 0, 8);
    std::memcpy(frame.data, data.constData(), frame.dlc);
    sendFrame(frame);
}

void CanInterface::writeToChannel(int channel, const CanFrame &frame)
{
    // 检查通道健康状态
    bool healthy = (channel == 0) ? m_can0Healthy : m_can1Healthy;
    if (!healthy) {
        qWarning() << "[CAN] CH" << channel << "TX: channel not healthy, skipping";
        return;
    }

#ifndef ACC20_NO_CAN_HARDWARE
    QCanBusDevice *device = (channel == 0) ? m_can0 : m_can1;

    if (!device) {
        qWarning() << "[CAN] CH" << channel << "TX: device is null";
        return;
    }

    QCanBusFrame qFrame;
    qFrame.setFrameId(frame.id);
    qFrame.setExtendedFrameFormat(true);  // 29-bit 扩展帧
    QByteArray payload(reinterpret_cast<const char*>(frame.data), frame.dlc);
    qFrame.setPayload(payload);

    qWarning() << "[CAN] CH" << channel << "TX: ID=0x" << QString::number(frame.id, 16)
               << "DLC=" << frame.dlc;

    bool ok = device->writeFrame(qFrame);
    if (!ok) {
        qWarning() << "[CAN] CH" << channel << "TX: writeFrame failed, error:"
                   << device->errorString();
    } else {
        qWarning() << "[CAN] CH" << channel << "TX: writeFrame success";
    }
#else
    // 桩模式: 仅打印日志
    qWarning() << "[CAN-Stub] TX CH" << channel
               << QString("ID=0x%1 DLC=%2").arg(frame.id, 8, 16, QChar('0')).arg(frame.dlc);
#endif
}

void CanInterface::processIncomingFrame(const CanFrame &frame, int channel)
{
    if (channel != 0 && channel != 1) {
        emit canError(QStringLiteral("收到非法 CAN 通道号"));
        return;
    }
    if (!validateFrame(frame)) {
        emit canError(QStringLiteral("丢弃非法 CAN 帧"));
        return;
    }

    const int64_t now = QDateTime::currentMSecsSinceEpoch();

    // 先更新实际收到该帧的物理通道健康状态。
    if (channel == 0) {
        m_can0LastRecv.restart();
        if (!m_can0Healthy) {
            m_can0Healthy = true;
            emit canStatusChanged(0, 1);
            switchToChannel(0);
        }
    } else {
        m_can1LastRecv.restart();
        if (!m_can1Healthy) {
            m_can1Healthy = true;
            emit canStatusChanged(1, 1);
            if (m_activeChannel < 0) {
                switchToChannel(1);
            }
        }
    }

    // 更新远端节点心跳。报文内 nodeId 必须与 CAN ID 源节点一致。
    if (frame.funcType() == CAN_FUNC_HEARTBEAT) {
        CanMsgHeartbeat heartbeat{};
        if (!frame.decode(heartbeat) ||
            heartbeat.nodeId != static_cast<uint8_t>(frame.sourceNode())) {
            emit canError(QStringLiteral("心跳载荷节点号与 CAN ID 不一致"));
            return;
        }
        const DpuNodeId nodeId = frame.sourceNode();
        m_nodeLastHeartbeat[nodeId] = now;
        if (!m_nodeOnline.value(nodeId, false)) {
            m_nodeOnline[nodeId] = true;
            emit nodeOnlineChanged(nodeId, true);
        }
    }

    // CAN-A/CAN-B 同一帧在 5 ms 内只交付一次。有效载荷不同不算重复。
    for (auto it = m_recentFrames.begin(); it != m_recentFrames.end();) {
        if (now - it.value().timestampMs >= FRAME_DEDUP_MS) {
            it = m_recentFrames.erase(it);
        } else {
            ++it;
        }
    }
    const QByteArray key = dedupKey(frame);
    const auto existing = m_recentFrames.constFind(key);
    if (existing != m_recentFrames.constEnd() &&
        existing.value().channel != channel &&
        now - existing.value().timestampMs < FRAME_DEDUP_MS) {
        return;
    }
    m_recentFrames.insert(key, RecentFrame{now, channel});

    emit frameReceived(frame);
}

void CanInterface::startHeartbeat()
{
    if (!m_heartbeatTimer->isActive()) {
        m_heartbeatTimer->start(HEARTBEAT_INTERVAL_MS);
        qDebug() << "[CAN] 通信健康监视已启动, 间隔"
                 << HEARTBEAT_INTERVAL_MS << "ms";
    }
}

void CanInterface::stopHeartbeat()
{
    if (m_heartbeatTimer->isActive()) {
        m_heartbeatTimer->stop();
        qDebug() << "[CAN] 心跳已停止";
    }
}

bool CanInterface::isConnected() const
{
    return m_can0Healthy || m_can1Healthy;
}

bool CanInterface::isRedundantHealthy() const
{
    return m_can0Healthy && m_can1Healthy;
}

bool CanInterface::isChannelHealthy(int channel) const
{
    return channel == 0 ? m_can0Healthy
         : channel == 1 ? m_can1Healthy
                        : false;
}

CanBusState CanInterface::channelState(int channel) const
{
    return isChannelHealthy(channel) ? CAN_BUS_ACTIVE : CAN_BUS_FAULT;
}

bool CanInterface::isNodeOnline(DpuNodeId nodeId) const
{
    return m_nodeOnline.value(nodeId, false);
}

int CanInterface::activeChannel() const
{
    return m_activeChannel;
}

void CanInterface::switchToChannel(int channel)
{
    if (m_activeChannel != channel) {
        qDebug() << "[CAN] 切换活动通道:" << m_activeChannel << "->" << channel;
        m_activeChannel = channel;
        emit channelSwitched(channel);
    }
}

void CanInterface::onHeartbeatTick()
{
    // 物理通道与远端节点健康监视；心跳发送由 DpuBase 负责。
    if (m_can0Healthy && m_can0LastRecv.elapsed() > HEARTBEAT_TIMEOUT_MS) {
        qWarning() << "[CAN] CAN0 心跳超时!";
        m_can0Healthy = false;
        emit canStatusChanged(0, 0);
        if (m_activeChannel == 0) {
            if (m_can1Healthy) {
                switchToChannel(1);
            } else {
                switchToChannel(-1);
            }
        }
    }

    if (m_can1Healthy && m_can1LastRecv.elapsed() > HEARTBEAT_TIMEOUT_MS) {
        qWarning() << "[CAN] CAN1 心跳超时!";
        m_can1Healthy = false;
        emit canStatusChanged(1, 0);
        if (m_activeChannel == 1) {
            switchToChannel(m_can0Healthy ? 0 : -1);
        }
    }

    const int64_t now = QDateTime::currentMSecsSinceEpoch();
    for (auto it = m_nodeLastHeartbeat.constBegin();
         it != m_nodeLastHeartbeat.constEnd(); ++it) {
        if (m_nodeOnline.value(it.key(), false) &&
            now - it.value() > HEARTBEAT_TIMEOUT_MS) {
            m_nodeOnline[it.key()] = false;
            emit nodeOnlineChanged(it.key(), false);
        }
    }
}

bool CanInterface::validateFrame(const CanFrame &frame) const
{
    if (frame.id > 0x1FFFFFFFU || frame.dlc > 8) {
        return false;
    }
    if (!isKnownDpuNode(frame.sourceNode(), false) ||
        !isKnownDpuNode(frame.targetNode(), true)) {
        return false;
    }
    switch (frame.funcType()) {
    case CAN_FUNC_RPM_DATA:
    case CAN_FUNC_PRESSURE_DATA:
    case CAN_FUNC_FUEL_DATA:
    case CAN_FUNC_STATUS_DATA:
    case CAN_FUNC_ALARM_DATA:
    case CAN_FUNC_COMMAND:
    case CAN_FUNC_HEARTBEAT:
    case CAN_FUNC_TRANSFER_REQ:
    case CAN_FUNC_TELEGRAPH:
    case CAN_FUNC_ENGINE_CMD:
        return true;
    }
    return false;
}

QByteArray CanInterface::dedupKey(const CanFrame &frame) const
{
    QByteArray key;
    key.reserve(5 + frame.dlc);
    key.append(reinterpret_cast<const char *>(&frame.id), sizeof(frame.id));
    key.append(static_cast<char>(frame.dlc));
    key.append(reinterpret_cast<const char *>(frame.data), frame.dlc);
    return key;
}

#ifndef ACC20_NO_CAN_HARDWARE

void CanInterface::onCan0FramesReceived()
{
    if (!m_can0) return;
    while (m_can0->framesAvailable()) {
        QCanBusFrame qFrame = m_can0->readFrame();
        if (qFrame.frameType() != QCanBusFrame::DataFrame ||
            !qFrame.hasExtendedFrameFormat() ||
            qFrame.payload().size() > 8) {
            emit canError(QStringLiteral("CAN0 收到非扩展数据帧或非法 DLC"));
            continue;
        }
        CanFrame frame;
        frame.id = qFrame.frameId();
        QByteArray payload = qFrame.payload();
        frame.dlc = static_cast<uint8_t>(qMin(payload.size(), 8));
        std::memset(frame.data, 0, 8);
        std::memcpy(frame.data, payload.constData(), frame.dlc);
        processIncomingFrame(frame, 0);
    }
}

void CanInterface::onCan1FramesReceived()
{
    if (!m_can1) return;
    while (m_can1->framesAvailable()) {
        QCanBusFrame qFrame = m_can1->readFrame();
        if (qFrame.frameType() != QCanBusFrame::DataFrame ||
            !qFrame.hasExtendedFrameFormat() ||
            qFrame.payload().size() > 8) {
            emit canError(QStringLiteral("CAN1 收到非扩展数据帧或非法 DLC"));
            continue;
        }
        CanFrame frame;
        frame.id = qFrame.frameId();
        QByteArray payload = qFrame.payload();
        frame.dlc = static_cast<uint8_t>(qMin(payload.size(), 8));
        std::memset(frame.data, 0, 8);
        std::memcpy(frame.data, payload.constData(), frame.dlc);
        processIncomingFrame(frame, 1);
    }
}

void CanInterface::onCan0Error(QCanBusDevice::CanBusError error)
{
    Q_UNUSED(error)
    qWarning() << "[CAN] CAN0 错误:" << (m_can0 ? m_can0->errorString() : "N/A");
    if (m_can0Healthy) {
        m_can0Healthy = false;
        emit canStatusChanged(0, 0);
        if (m_activeChannel == 0) {
            if (m_can1Healthy) {
                switchToChannel(1);
            } else {
                switchToChannel(-1);
            }
        }
    }
}

void CanInterface::onCan1Error(QCanBusDevice::CanBusError error)
{
    Q_UNUSED(error)
    qWarning() << "[CAN] CAN1 错误:" << (m_can1 ? m_can1->errorString() : "N/A");
    if (m_can1Healthy) {
        m_can1Healthy = false;
        emit canStatusChanged(1, 0);
    }
}

#endif // ACC20_NO_CAN_HARDWARE
