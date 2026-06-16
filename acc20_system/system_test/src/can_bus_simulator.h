/*
 * @file can_bus_simulator.h
 * @brief CAN总线模拟器
 *
 * 模拟完整CAN总线环境，连接所有DPU节点
 * 支持消息路由、广播、消息记录和回放
 *
 * 功能:
 *   - 模拟CAN总线，连接所有DPU节点
 *   - 消息路由: 根据CAN ID中的目标节点分发
 *   - 广播支持: 目标为NODE_BROADCAST的消息发送给所有节点
 *   - 消息记录: 记录所有经过总线的消息
 *   - 消息回放: 按时间顺序重放记录的消息
 */
#ifndef CAN_BUS_SIMULATOR_H
#define CAN_BUS_SIMULATOR_H

#include <QObject>
#include <QMap>
#include <QList>
#include <QTimer>
#include <QElapsedTimer>

#include "can_protocol.h"

class DpuNodeSimulator;

/// CAN总线消息记录条目
struct CanBusLogEntry {
    CanFrame   frame;          ///< CAN帧
    int64_t    timestamp;      ///< 时间戳 (ms)
    int        channel;        ///< 通道号 (0=CAN0, 1=CAN1)
    QString    sourceName;     ///< 发送节点名称
    QString    targetName;     ///< 目标节点名称
};

/// CAN总线模拟器
/// 模拟CAN总线环境，实现消息路由和广播
class CanBusSimulator : public QObject {
    Q_OBJECT

public:
    /// 构造函数
    /// @param parent Qt父对象
    explicit CanBusSimulator(QObject *parent = nullptr);

    /// 析构函数
    ~CanBusSimulator();

    // ===================== 节点管理 =====================

    /// 注册DPU节点到总线
    /// @param nodeId 节点ID
    /// @param simulator 节点模拟器实例
    void registerNode(DpuNodeId nodeId, DpuNodeSimulator *simulator);

    /// 注销DPU节点
    /// @param nodeId 节点ID
    void unregisterNode(DpuNodeId nodeId);

    /// 获取已注册节点数量
    int nodeCount() const { return m_nodes.size(); }

    /// 获取所有已注册节点ID
    QList<DpuNodeId> registeredNodes() const { return m_nodes.keys(); }

    // ===================== 消息收发 =====================

    /// 注入CAN帧到总线 (模拟发送)
    /// @param frame CAN帧
    /// @param channel 通道号 (默认0)
    void injectFrame(const CanFrame &frame, int channel = 0);

    /// 向指定节点发送帧
    /// @param frame CAN帧
    /// @param targetNodeId 目标节点ID
    void sendToNode(const CanFrame &frame, DpuNodeId targetNodeId);

    /// 广播帧到所有节点
    /// @param frame CAN帧
    void broadcastFrame(const CanFrame &frame);

    // ===================== 消息记录 =====================

    /// 清空消息日志
    void clearLog();

    /// 获取消息日志数量
    int logCount() const { return m_logEntries.size(); }

    /// 获取指定索引的日志条目
    const CanBusLogEntry &logEntry(int index) const;

    /// 获取所有日志条目
    const QList<CanBusLogEntry> &logEntries() const { return m_logEntries; }

    // ===================== 回放 =====================

    /// 开始回放记录的消息
    /// @param speed 回放速度倍率 (1.0=实时)
    void startReplay(double speed = 1.0);

    /// 停止回放
    void stopReplay();

    /// 是否正在回放
    bool isReplaying() const { return m_replaying; }

    // ===================== 统计 =====================

    /// 总发送帧数
    int64_t totalFramesSent() const { return m_totalFramesSent; }

    /// 总接收帧数
    int64_t totalFramesReceived() const { return m_totalFramesReceived; }

    /// 总错误帧数
    int64_t totalErrors() const { return m_totalErrors; }

signals:
    /// 帧已路由到目标节点
    /// @param targetNodeId 目标节点ID
    /// @param frame CAN帧
    void frameRouted(DpuNodeId targetNodeId, const CanFrame &frame);

    /// 帧已广播到所有节点
    /// @param frame CAN帧
    void frameBroadcasted(const CanFrame &frame);

    /// 总线错误
    /// @param errorMsg 错误描述
    void busError(const QString &errorMsg);

    /// 回放完成
    void replayFinished();

private slots:
    void onReplayTick();

private:
    /// 路由CAN帧到目标节点
    void routeFrame(const CanFrame &frame, int channel);

    // ---- 节点注册表 ----
    QMap<DpuNodeId, DpuNodeSimulator*> m_nodes;  ///< 节点ID -> 模拟器

    // ---- 消息日志 ----
    QList<CanBusLogEntry> m_logEntries;  ///< 消息日志

    // ---- 回放控制 ----
    QTimer *m_replayTimer;     ///< 回放定时器
    bool    m_replaying;       ///< 是否正在回放
    int     m_replayIndex;     ///< 当前回放索引
    double  m_replaySpeed;     ///< 回放速度倍率
    int64_t m_replayStartTime; ///< 回放开始时间

    // ---- 统计 ----
    int64_t m_totalFramesSent;     ///< 总发送帧数
    int64_t m_totalFramesReceived;  ///< 总接收帧数
    int64_t m_totalErrors;          ///< 总错误帧数

    // ---- 时间 ----
    QElapsedTimer m_elapsedTimer;  ///< 计时器
};

#endif // CAN_BUS_SIMULATOR_H
