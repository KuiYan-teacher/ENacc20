/*
 * @file bridge_controller.h
 * @brief 驾驶台控制器
 *
 * 驾驶台DPU的核心控制器，继承自DpuBase（来自common/dpu_base.h）
 * 聚合: EngineDataModel, ControlPositionManager, AlarmManager, BridgeConfig
 * 负责处理CAN消息、车钟命令、控制权切换、紧急停车等
 *
 * 节点ID: NODE_ACP (0x0A)
 * 对标 Kongsberg ACC20 驾驶台BMU(Bridge Manoeuvring Unit)
 */
#ifndef BRIDGE_CONTROLLER_H
#define BRIDGE_CONTROLLER_H

#include <QObject>
#include <QTimer>
#include <QVector>

// 使用公共 CAN 协议类型和DPU基类
#include "../../../common/can_protocol.h"
#include "../../../common/can_interface.h"
#include "../../../common/dpu_base.h"

#ifdef ACC20_NO_CAN_HARDWARE
// Windows开发模式：CAN硬件不可用，使用桩实现
// 实际部署时由 common/canbus_stub.h 提供
struct QCanBusFrame {
    quint32 frameId() const { return 0; }
    QByteArray payload() const { return QByteArray(); }
};
#else
class QCanBusFrame;
#endif

class EngineDataModel;
class ControlPositionManager;
class AlarmManager;
class BridgeConfig;

/// 驾驶台控制器
/// 作为驾驶台DPU的"大脑"，协调数据模型、通信、控制逻辑、报警管理
class BridgeController : public DpuBase {
    Q_OBJECT

public:
    explicit BridgeController(QObject *parent = nullptr);
    ~BridgeController();

    /// DpuBase 接口实现
    bool initialize() override { return initialize(QString()); }

    /// 初始化系统 (带配置路径)
    bool initialize(const QString &configPath);

    /// 获取节点ID (NODE_ACP = 0x0A)
    DpuNodeId getNodeId() const override { return NODE_ACP; }

    /// 获取各子系统
    EngineDataModel *dataModel() const { return m_dataModel; }
    ControlPositionManager *controlPosition() const { return m_ctrlPos; }
    AlarmManager *alarmManager() const { return m_alarmMgr; }
    BridgeConfig *config() const { return m_config; }

public slots:
    /// 外部 CAN 帧处理入口（连接 `CanInterface::frameReceived`）
    void handleCanFrame(const CanFrame &frame);

    // ===================== 操作接口 =====================

    /// 更新车钟手柄位置
    void updateLeverPosition(int pos);

    /// 请求控制权切换
    void requestControlChange(int target);

    /// 确认控制权切换
    void confirmControlTransfer(int toPosition);

    /// 拒绝控制权切换
    void rejectControlTransfer(int toPosition);

    // ===================== 转换开关状态同步 =====================
    /// 设置机旁转换开关位置（从CAN消息同步）
    void setLocalSwitchPosition(LocalSwitchPosition pos);

    /// 设置集控室转换开关位置（从CAN消息同步）
    void setEcrSwitchPosition(EcrSwitchPosition pos);

    /// 获取机旁转换开关位置
    LocalSwitchPosition localSwitchPosition() const;

    /// 获取集控室转换开关位置
    EcrSwitchPosition ecrSwitchPosition() const;

    /// 紧急停车
    void emergencyStop();

    /// 复位紧急停车
    void resetEmergencyStop();

    /// 确认报警
    void acknowledgeAlarms();

    /// 取消降速
    void cancelSlowdown();

    /// 取消停车
    void cancelShutdown();

    // ===================== DpuBase 接口实现 =====================
    void processCanFrame(const CanFrame &frame) override;

signals:
    /// 系统初始化完成
    void initialized(bool success);

    /// 通信状态变化
    void commStatusChanged(bool canOk, bool modbusOk);

    /// 控制权切换请求（需要UI确认）
    void transferRequested(int from, int to);

private:
    void connectSignals();
    void connectDemoSignals();

#ifdef ACC20_NO_CAN_HARDWARE
    void onCanFrameReceived(const QCanBusFrame &) {}
#else
    void onCanFrameReceived(const QCanBusFrame &frame);
#endif

    void onDataRefresh();

    /// 处理来自其他DPU的CAN消息（内部方法）
    void processCanFrameInternal(quint32 id, const QByteArray &data);

    /// 发送车钟命令到CAN总线
    void sendTelegraphCommand(int leverPos, int gear, int auxState);

    /// 发送主机控制命令到CAN总线
    void sendEngineCommand(int command, int param);

    /// 发送控制权切换请求CAN消息
    void sendTransferRequest(ControlPosition from, ControlPosition to, int requestType);

    // 子系统
    EngineDataModel *m_dataModel;
    ControlPositionManager *m_ctrlPos;
    AlarmManager *m_alarmMgr;
    BridgeConfig *m_config;
};

#endif // BRIDGE_CONTROLLER_H
