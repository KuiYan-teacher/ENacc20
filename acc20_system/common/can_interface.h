#ifndef ACC20_CAN_INTERFACE_H
#define ACC20_CAN_INTERFACE_H

#include <QObject>
#include <QTimer>
#include <QElapsedTimer>
#include <QMap>
#include <QHash>

#include "can_protocol.h"

#ifndef ACC20_NO_CAN_HARDWARE
#include <QCanBusDevice>
#include <QCanBusFrame>
#endif

// ============================================================
// ACC20 CAN 双冗余通信接口
// 管理 CAN0 (主总线) 和 CAN1 (冗余总线)，
// 实现心跳检测、自动故障切换、帧收发
//
// 条件编译:
//   定义 ACC20_NO_CAN_HARDWARE 时使用桩实现 (Windows开发用)
//   未定义时使用 Qt SerialBus (QCanBusDevice)
// ============================================================

class CanInterface : public QObject {
    Q_OBJECT

public:
    /// 构造函数
    /// @param localNodeId 本节点 ID, 用于心跳发送
    /// @param parent Qt 父对象
    explicit CanInterface(DpuNodeId localNodeId, QObject *parent = nullptr);

    /// 析构函数, 释放 CAN 设备资源
    ~CanInterface();

    /// 初始化 CAN 接口
    /// @param can0Name CAN0 接口名 (Linux: "can0", Windows桩: "can0")
    /// @param can1Name CAN1 接口名 (Linux: "can1", Windows桩: "can1")
    /// @param baudRate 波特率 (默认 250000 bps)
    /// @return true=至少一个通道连接成功
    bool initialize(const QString &can0Name = "can0",
                    const QString &can1Name = "can1",
                    int baudRate = 250000);

    /// 发送 CAN 帧 (双路同时发送)
    /// @param frame 要发送的 CanFrame
    void sendFrame(const CanFrame &frame);

    /// 发送 CAN 帧 (便捷方法, 自动构造 CAN ID)
    /// @param func  功能类型
    /// @param src   源节点
    /// @param dst   目标节点
    /// @param data  数据负载 (最多8字节)
    /// @param sub   子类型 (默认0)
    void sendFrame(CanFunctionType func, DpuNodeId src, DpuNodeId dst,
                   const QByteArray &data, uint8_t sub = 0);

    /// 处理接收到的 CAN 帧 (供外部调用, 如桩模式)
    /// @param frame 接收到的帧
    /// @param channel 通道号 (0=CAN0, 1=CAN1)
    void processIncomingFrame(const CanFrame &frame, int channel);

    /// 启动通信健康监视。节点心跳由 DpuBase 统一发送。
    void startHeartbeat();

    /// 停止心跳发送
    void stopHeartbeat();

    /// 是否已连接 (至少一个通道正常)
    bool isConnected() const;

    /// 双通道是否均正常
    bool isRedundantHealthy() const;

    /// 当前活动通道 (0=CAN0, 1=CAN1, -1=无)
    int activeChannel() const;

    /// 指定物理通道是否健康。
    bool isChannelHealthy(int channel) const;

    /// 指定物理通道的协议状态。
    CanBusState channelState(int channel) const;

    /// 远端节点是否在 300 ms 心跳窗口内在线。
    bool isNodeOnline(DpuNodeId nodeId) const;

    /// 获取本节点 ID
    DpuNodeId localNodeId() const { return m_localNodeId; }

signals:
    /// 收到有效 CAN 帧 (已去重, 优先主总线)
    void frameReceived(const CanFrame &frame);

    /// CAN 通道状态变化
    /// @param channel 通道号 (0=CAN0, 1=CAN1)
    /// @param healthy  true=正常, false=故障
    void canStatusChanged(int channel, int healthy);

    /// 活动通道切换
    /// @param newChannel 新活动通道号
    void channelSwitched(int newChannel);

    /// CAN 错误
    /// @param errorMsg 错误描述
    void canError(const QString &errorMsg);

    /// 远端节点在线状态变化。
    void nodeOnlineChanged(DpuNodeId nodeId, bool online);

private slots:
    void onHeartbeatTick();

#ifndef ACC20_NO_CAN_HARDWARE
    void onCan0FramesReceived();
    void onCan1FramesReceived();
    void onCan0Error(QCanBusDevice::CanBusError error);
    void onCan1Error(QCanBusDevice::CanBusError error);
#endif

private:
    struct RecentFrame {
        int64_t timestampMs;
        int channel;
    };

    /// 连接单个 CAN 设备
    bool connectCanDevice(const QString &interfaceName, int channel);

    /// 切换活动通道
    void switchToChannel(int channel);

    /// 发送原始帧到指定通道
    void writeToChannel(int channel, const CanFrame &frame);

    /// 校验扩展 CAN 帧的协议字段。
    bool validateFrame(const CanFrame &frame) const;

    /// 构造双总线接收去重键。
    QByteArray dedupKey(const CanFrame &frame) const;

    // ---- 成员变量 ----
    DpuNodeId m_localNodeId;     ///< 本节点 ID

#ifndef ACC20_NO_CAN_HARDWARE
    QCanBusDevice *m_can0;      ///< CAN0 主总线设备
    QCanBusDevice *m_can1;      ///< CAN1 冗余总线设备
#endif

    QTimer *m_heartbeatTimer;    ///< 心跳定时器

    // 通道健康状态
    bool m_can0Healthy;          ///< CAN0 是否正常
    bool m_can1Healthy;          ///< CAN1 是否正常
    int  m_activeChannel;        ///< 当前活动通道 (-1=无)

    // 心跳超时检测
    QElapsedTimer m_can0LastRecv;  ///< CAN0 最后接收时间
    QElapsedTimer m_can1LastRecv;  ///< CAN1 最后接收时间

    // 帧去重与远端节点心跳表
    QHash<QByteArray, RecentFrame> m_recentFrames;
    QMap<DpuNodeId, int64_t> m_nodeLastHeartbeat;
    QMap<DpuNodeId, bool> m_nodeOnline;
    int m_baudRate;

    // 常量
    static constexpr int HEARTBEAT_INTERVAL_MS = 100;  ///< 心跳发送间隔 (ms)
    static constexpr int HEARTBEAT_TIMEOUT_MS  = 300;  ///< 心跳超时阈值 (ms)
    static constexpr int FRAME_DEDUP_MS       = 5;    ///< 帧去重时间窗口 (ms)
};

#endif // ACC20_CAN_INTERFACE_H
