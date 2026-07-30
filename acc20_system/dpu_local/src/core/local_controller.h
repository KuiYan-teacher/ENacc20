#ifndef LOCAL_CONTROLLER_H
#define LOCAL_CONTROLLER_H

#include <QVector>
#include "dpu_base.h"
#include "enums.h"

#ifdef ACC20_NO_CAN_HARDWARE
#include "canbus_stub.h"
#else
class QCanBusFrame;
#endif

class EngineDataModel;
class LocalConfig;

/// 机旁DPU控制器
/// 对标 Kongsberg ACC20 系统的 LCP (Local Control Panel) 节点
/// 节点ID: NODE_LCP(0x0C)
/// 特点: 具有最高控制优先级，可强制取得控制权，直接控制主机起动/停车/换向
class LocalController : public DpuBase {
    Q_OBJECT

public:
    explicit LocalController(QObject *parent = nullptr);
    ~LocalController();

    /// 初始化系统
    bool initialize() override;
    bool initialize(const QString &configPath);

    /// DpuBase CAN 帧入口
    void processCanFrame(const CanFrame &frame) override;

    /// 获取各子系统
    EngineDataModel *dataModel() const { return m_dataModel; }
    LocalConfig *config() const { return m_config; }

    // ===================== 控制权管理 =====================
    /// 强制取得控制权（机旁具有最高优先级）
    void forceTakeControl();

    /// 交出控制权到集控室
    void yieldControlToEcr();

    /// 交出控制权到驾驶台
    void yieldControlToBridge();

    /// 交出控制权（根据ECR开关决定目标位置）
    void yieldControl();

    // ===================== 转换开关操作 =====================
    /// 设置机旁转换开关位置 (Local/Remote)
    void setLocalSwitchPosition(LocalSwitchPosition pos);

    /// 获取机旁转换开关位置
    LocalSwitchPosition localSwitchPosition() const { return m_localSwitch; }

    /// 设置集控室转换开关位置 (ECR/BR) - 用于状态同步
    void setEcrSwitchPosition(EcrSwitchPosition pos);

    /// 获取集控室转换开关位置
    EcrSwitchPosition ecrSwitchPosition() const { return m_ecrSwitch; }

    // ===================== 直接主机控制 =====================
    /// 直接起动主机
    void directStart();

    /// 直接停车
    void directStop();

    /// 直接换向（正车）
    void directAhead();

    /// 直接换向（倒车）
    void directAstern();

    // ===================== 紧急操作 =====================
    /// 紧急停车（最高优先级，立即执行）
    void emergencyStop();

    /// 复位紧急停车
    void resetEmergencyStop();

    // ===================== 辅助功能 =====================
    /// 确认报警
    void acknowledgeAlarms();

    /// 取消降速
    void cancelSlowdown();

    /// 取消停车
    void cancelShutdown();

signals:
    /// 系统初始化完成
    void initialized(bool success);

    /// 控制权已取得
    void controlTaken();

    /// 起动命令已发送
    void startCommandSent();

    /// 停车命令已发送
    void stopCommandSent();

    /// 换向命令已发送
    void reverseCommandSent(int direction);

    /// 紧急停车激活
    void emergencyStopActivated();

    /// 紧急停车复位
    void emergencyStopReset();

public slots:
    /// 外部 CAN 帧处理入口（连接 CanInterface::frameReceived）
    void handleCanFrame(const CanFrame &frame);

private:
    void connectSignals();

#ifdef ACC20_NO_CAN_HARDWARE
    void onCanFrameReceived(const QCanBusFrame &) {}
#else
    void onCanFrameReceived(const QCanBusFrame &frame);
#endif

    void processCanMessage(quint32 id, const QByteArray &data);
    void sendCanMessage(CanFunctionType func, DpuNodeId dst, const QByteArray &data);
    void sendEngineCommand(EngineCommandType command, int targetRpm = 0,
                           uint8_t targetDirection = 0,
                           DpuNodeId dst = NODE_MEI);
    void sendTransferResponse(ControlPosition from, ControlPosition to, int responseType);

    // 子系统
    EngineDataModel *m_dataModel;
    LocalConfig *m_config;

    // 当前控制状态
    bool m_inLocalControl;

    // 转换开关状态
    LocalSwitchPosition m_localSwitch;
    EcrSwitchPosition m_ecrSwitch;
};

#endif // LOCAL_CONTROLLER_H
