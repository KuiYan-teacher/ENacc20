/*
 * @file dpu_node_simulator.h
 * @brief DPU节点模拟器基类
 *
 * 创建各DPU节点的模拟实例，用于集成测试
 * 支持注入测试数据、验证输出行为
 *
 * 模拟的DPU节点:
 *   - ESU (安全单元)
 *   - RPMU (转速检测)
 *   - DGU (调速器)
 *   - MEI (主机接口)
 *   - LTU (车钟)
 *   - ACP (驾驶台控制面板)
 *   - PBT (集控室按钮车钟)
 *   - MPP (多功能面板)
 */
#ifndef DPU_NODE_SIMULATOR_H
#define DPU_NODE_SIMULATOR_H

#include <QObject>
#include <QMap>
#include <QTimer>

#include "can_protocol.h"

class CanBusSimulator;

/// DPU节点模拟状态
struct DpuSimState {
    DpuNodeId     nodeId;       ///< 节点ID
    DpuNodeState  nodeState;    ///< 节点状态
    bool          initialized;  ///< 是否已初始化
    int64_t       uptime;       ///< 运行时间 (ms)
    int           heartbeatCount; ///< 心跳计数
};

/// DPU节点模拟器基类
/// 为每个DPU节点提供模拟实现，支持数据注入和行为验证
class DpuNodeSimulator : public QObject {
    Q_OBJECT

public:
    /// 构造函数
    /// @param nodeId 节点ID
    /// @param parent Qt父对象
    explicit DpuNodeSimulator(DpuNodeId nodeId, QObject *parent = nullptr);

    /// 析构函数
    virtual ~DpuNodeSimulator();

    // ===================== 公共接口 =====================

    /// 获取节点ID
    DpuNodeId nodeId() const { return m_state.nodeId; }

    /// 获取节点名称
    QString nodeName() const { return dpuNodeName(m_state.nodeId); }

    /// 获取节点状态
    DpuSimState state() const { return m_state; }

    /// 是否已初始化
    bool isInitialized() const { return m_state.initialized; }

    /// 初始化节点
    virtual bool initialize();

    /// 重置节点状态
    virtual void reset();

    // ===================== CAN通信 =====================

    /// 设置CAN总线模拟器
    void setCanBus(CanBusSimulator *bus);

    /// 发送CAN帧到总线
    void sendFrame(const CanFrame &frame);

    /// 接收CAN帧 (由CanBusSimulator调用)
    virtual void onCanFrameReceived(const CanFrame &frame);

    // ===================== 测试数据注入 =====================

    /// 设置节点状态
    void setNodeState(DpuNodeState state);

    /// 获取发送的帧记录
    const QList<CanFrame> &sentFrames() const { return m_sentFrames; }

    /// 获取接收的帧记录
    const QList<CanFrame> &receivedFrames() const { return m_receivedFrames; }

    /// 清空帧记录
    void clearFrameLog();

    /// 获取指定功能类型的发送帧数量
    int sentFrameCount(CanFunctionType func) const;

    /// 获取指定功能类型的接收帧数量
    int receivedFrameCount(CanFunctionType func) const;

    /// 获取最后发送的指定功能类型的帧
    CanFrame lastSentFrame(CanFunctionType func) const;

signals:
    /// 节点状态变化
    void stateChanged(DpuNodeState newState);

    /// 收到CAN帧
    void frameReceived(const CanFrame &frame);

    /// 发送CAN帧
    void frameSent(const CanFrame &frame);

protected:
    // ---- 节点状态 ----
    DpuSimState m_state;     ///< 节点模拟状态

    // ---- CAN总线 ----
    CanBusSimulator *m_canBus;  ///< CAN总线模拟器

    // ---- 帧记录 ----
    QList<CanFrame> m_sentFrames;     ///< 发送帧记录
    QList<CanFrame> m_receivedFrames; ///< 接收帧记录

    // ---- 定时器 ----
    QTimer *m_heartbeatTimer;  ///< 心跳定时器
};

#endif // DPU_NODE_SIMULATOR_H
