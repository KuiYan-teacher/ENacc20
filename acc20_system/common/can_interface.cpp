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
    , m_heartbeatSeq(0)
    , m_lastFrameId(0)
    , m_lastFrameTime(0)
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

    Q_UNUSED(baudRate)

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
    device->setConfigurationParameter(QCanBusDevice::BitRateKey, 250000);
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

#ifndef ACC20_NO_CAN_HARDWARE
    QCanBusDevice *device = (channel == 0) ? m_can0 : m_can1;

    if (!device) {
        qWarning() << "[CAN] CH" << channel << "TX: device is null";
        return;
    }

    // vcan 设备可能状态不是 ConnectedState，但仍然可以发送
    // 只要设备存在且 healthy，就尝试发送
    if (!healthy) {
        qWarning() << "[CAN] CH" << channel << "TX: channel not healthy, skipping";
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
    // 帧去重: 如果在 FRAME_DEDUP_MS 内收到相同 ID 的帧, 忽略
    int64_t now = QDateTime::currentMSecsSinceEpoch();
    if (frame.id == m_lastFrameId && (now - m_lastFrameTime) < FRAME_DEDUP_MS) {
        return;  // 重复帧, 跳过
    }
    m_lastFrameId = frame.id;
    m_lastFrameTime = now;

    // 更新通道接收时间
    if (channel == 0) {
        m_can0LastRecv.start();
        if (!m_can0Healthy) {
            m_can0Healthy = true;
            emit canStatusChanged(0, 1);
        }
    } else {
        m_can1LastRecv.start();
        if (!m_can1Healthy) {
            m_can1Healthy = true;
            emit canStatusChanged(1, 1);
        }
    }

    // 冗余去重: 如果当前使用 CAN0 且 CAN0 正常, 忽略 CAN1 的帧
    if (channel == 1 && m_activeChannel == 0 && m_can0Healthy) {
        return;
    }

    // 转发有效帧
    emit frameReceived(frame);
}

void CanInterface::startHeartbeat()
{
    if (!m_heartbeatTimer->isActive()) {
        m_heartbeatSeq = 0;
        m_heartbeatTimer->start(HEARTBEAT_INTERVAL_MS);
        qDebug() << "[CAN] 心跳已启动, 间隔" << HEARTBEAT_INTERVAL_MS << "ms";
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
    // ---- 发送本节点心跳 ----
    CanMsgHeartbeat hb;
    std::memset(&hb, 0, sizeof(hb));
    hb.nodeId = static_cast<uint8_t>(m_localNodeId);
    hb.canAStatus = m_can0Healthy ? static_cast<uint8_t>(CAN_BUS_ACTIVE)
                                   : static_cast<uint8_t>(CAN_BUS_FAULT);
    hb.canBStatus = m_can1Healthy ? static_cast<uint8_t>(CAN_BUS_ACTIVE)
                                   : static_cast<uint8_t>(CAN_BUS_FAULT);
    hb.uptime = m_heartbeatSeq;

    CanFrame frame;
    frame.from(hb);
    frame.id = CanFrame::makeCanId(CAN_FUNC_HEARTBEAT, m_localNodeId,
                                    NODE_BROADCAST);
    sendFrame(frame);

    // 序号循环递增 (0~25, 约2.5秒一个周期)
    m_heartbeatSeq = (m_heartbeatSeq + 1) % 26;

    // ---- 心跳超时检测 ----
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
    }
}

#ifndef ACC20_NO_CAN_HARDWARE

void CanInterface::onCan0FramesReceived()
{
    if (!m_can0) return;
    while (m_can0->framesAvailable()) {
        QCanBusFrame qFrame = m_can0->readFrame();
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
