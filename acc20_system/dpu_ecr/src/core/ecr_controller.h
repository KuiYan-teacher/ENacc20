#ifndef ECR_CONTROLLER_H
#define ECR_CONTROLLER_H

#include <QVector>
#include "dpu_base.h"
#include "enums.h"

#ifdef ACC20_NO_CAN_HARDWARE
#include "canbus_stub.h"
#else
class QCanBusFrame;
#endif

class EngineDataModel;
class ControlPositionManager;
class EcrConfig;

/// 集控室DPU控制器
/// 对标 Kongsberg ACC20 系统的 MPP(多功能面板)
/// 节点ID: NODE_MPP(0x09)。NODE_PBT(0x08) 只保留给独立物理节点。
/// 功能: 从驾驶台获取控制权、向机旁交出控制权、按钮式车钟操作
class EcrController : public DpuBase {
    Q_OBJECT

public:
    explicit EcrController(QObject *parent = nullptr);
    ~EcrController();

    /// 初始化系统
    bool initialize() override;
    bool initialize(const QString &configPath);

    /// DpuBase CAN 帧入口
    void processCanFrame(const CanFrame &frame) override;

    /// 获取各子系统
    EngineDataModel *dataModel() const { return m_dataModel; }
    ControlPositionManager *controlPosition() const { return m_ctrlPos; }
    EcrConfig *config() const { return m_config; }

    // ===================== 按钮式车钟操作 =====================
    /// 按钮式车钟发送挡位命令（不同于驾驶台的手柄车钟）
    void sendTelegraphCommand(TelegraphGear gear);

    /// 按钮式车钟发送转速设定
    void sendTelegraphRpm(int rpm);

    // ===================== 控制权管理 =====================
    /// 从驾驶台获取控制权
    void requestControlFromBridge();

    /// 向机旁交出控制权
    void yieldControlToLocal();

    /// 请求控制权切换
    void requestControlChange(ControlPosition target);

    // ===================== 转换开关操作 =====================
    /// 设置机旁转换开关位置
    void setLocalSwitchPosition(LocalSwitchPosition pos);

    /// 设置集控室转换开关位置
    void setEcrSwitchPosition(EcrSwitchPosition pos);

    /// 获取机旁转换开关位置
    LocalSwitchPosition localSwitchPosition() const;

    /// 获取集控室转换开关位置
    EcrSwitchPosition ecrSwitchPosition() const;

    // ===================== 辅车钟 =====================
    /// 设置辅车钟状态
    void setAuxTelegraph(AuxTelegraphState state);

    // ===================== 报警管理 =====================
    /// 确认报警
    void acknowledgeAlarms();

    /// 取消降速
    void cancelSlowdown();

    /// 取消停车
    void cancelShutdown();

    // ===================== 紧急操作 =====================
    /// 紧急停车
    void emergencyStop();

    /// 复位紧急停车
    void resetEmergencyStop();

signals:
    /// 系统初始化完成
    void initialized(bool success);

    /// 通信状态变化
    void commStatusChanged(bool canOk);

    /// 按钮式车钟命令已发送
    void telegraphCommandSent(TelegraphGear gear);

    /// 控制权切换请求
    void controlTransferRequested(ControlPosition from, ControlPosition to);

public slots:
    /// 外部 CAN 帧处理入口（连接 CanInterface::frameReceived）
    void handleCanFrame(const CanFrame &frame);

private:
    void connectSignals();
    void connectDemoSignals();

#ifdef ACC20_NO_CAN_HARDWARE
    void onCanFrameReceived(const QCanBusFrame &) {}
#else
    void onCanFrameReceived(const QCanBusFrame &frame);
#endif

    void processCanMessage(quint32 id, const QByteArray &data);
    void sendCanMessage(CanFunctionType func, DpuNodeId dst, const QByteArray &data);
    void sendTransferResponse(ControlPosition to, int responseType);

    // 子系统
    EngineDataModel *m_dataModel;
    ControlPositionManager *m_ctrlPos;
    EcrConfig *m_config;

    // 当前按钮式车钟挡位
    TelegraphGear m_currentTelegraphGear;
};

#endif // ECR_CONTROLLER_H
