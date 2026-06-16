#ifndef ACC20_DPU_BASE_H
#define ACC20_DPU_BASE_H

#include <QObject>
#include <QTimer>
#include <QMap>

#include "can_protocol.h"
#include "can_interface.h"

// ============================================================
// ACC20 DPU 节点抽象基类
// 所有 DPU 节点 (ESU, RPMU, DGU, MEI, LTU, ACP 等)
// 均继承此基类, 实现统一的初始化、心跳、状态上报接口
// ============================================================

class DpuBase : public QObject {
    Q_OBJECT

public:
    /// 构造函数
    /// @param nodeId   本节点 ID
    /// @param nodeName 节点名称 (用于日志和显示)
    /// @param parent   Qt 父对象
    explicit DpuBase(DpuNodeId nodeId, const QString &nodeName,
                     QObject *parent = nullptr);

    /// 析构函数
    virtual ~DpuBase();

    // ===================== 纯虚接口 (子类必须实现) =====================

    /// 初始化节点 (加载配置、启动定时器等)
    virtual bool initialize() = 0;

    /// 处理接收到的 CAN 帧
    /// @param frame CAN 帧
    virtual void processCanFrame(const CanFrame &frame) = 0;

    /// 获取本节点 ID
    virtual DpuNodeId getNodeId() const;

    /// 获取本节点名称
    virtual QString getNodeName() const;

    // ===================== 公共方法 =====================

    /// 发送 CAN 帧 (通过 m_canInterface)
    /// @param func  功能类型
    /// @param dst   目标节点
    /// @param data  数据负载
    /// @param sub   子类型 (默认0)
    void sendCanFrame(CanFunctionType func, DpuNodeId dst,
                      const QByteArray &data, uint8_t sub = 0);

    /// 发送 CAN 帧 (使用 CanFrame 结构体)
    void sendCanFrame(const CanFrame &frame);

    /// 启动心跳定时器
    void startHeartbeat(int intervalMs = 100);

    /// 停止心跳定时器
    void stopHeartbeat();

    /// 发送本节点状态消息 (广播)
    void sendStatus();

    /// 设置 CAN 接口 (由外部注入)
    void setCanInterface(CanInterface *canIf);

    /// 获取节点当前状态
    DpuNodeState nodeState() const { return m_nodeState; }

    /// 设置节点状态
    void setNodeState(DpuNodeState state);

    /// 获取固件版本
    QString firmwareVersion() const {
        return QString("%1.%2").arg(m_fwMajor).arg(m_fwMinor);
    }

signals:
    /// 数据更新信号 (子类在处理完 CAN 帧后触发)
    void dataUpdated();

    /// 报警触发信号
    /// @param alarmId   报警 ID
    /// @param alarmType 报警类型
    /// @param message   报警描述
    void alarmTriggered(uint16_t alarmId, uint8_t alarmType,
                        const QString &message);

    /// 节点状态变化信号
    void nodeStateChanged(DpuNodeId nodeId, DpuNodeState newState);

protected slots:
    /// 心跳定时器槽
    virtual void onHeartbeatTick();

    /// 数据刷新定时器槽 (子类可重写, 用于周期性发送数据)
    virtual void onDataRefresh();

protected:
    // ---- 节点标识 ----
    DpuNodeId  m_nodeId;       ///< 本节点 ID
    QString    m_nodeName;     ///< 节点名称

    // ---- CAN 通信 ----
    CanInterface *m_canInterface;  ///< CAN 接口指针 (外部注入, 非拥有)

    // ---- 定时器 ----
    QTimer *m_heartbeatTimer;     ///< 心跳定时器
    QTimer *m_dataRefreshTimer;    ///< 数据刷新定时器

    // ---- 节点状态 ----
    DpuNodeState m_nodeState;     ///< 当前节点状态
    uint8_t m_fwMajor;            ///< 固件主版本
    uint8_t m_fwMinor;            ///< 固件次版本

    // ---- 心跳计数 ----
    uint8_t m_heartbeatCounter;   ///< 心跳计数器 (0~25)
};

#endif // ACC20_DPU_BASE_H
