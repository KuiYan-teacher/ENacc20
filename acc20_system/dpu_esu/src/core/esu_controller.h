/*
 * @file esu_controller.h
 * @brief 安全单元控制器
 *
 * 主机安全单元DPU的核心控制器，继承自DpuBase（来自common/dpu_base.h）
 * 聚合: SafetyLogic, SafetySensor, EsuConfig
 * 负责处理CAN消息、安全参数监测、报警发送、安全动作执行
 *
 * 节点ID: NODE_ESU (0x01)
 * 独立于主控系统运行，确保安全功能不受主系统故障影响
 *
 * 对标 Kongsberg ACC20 系统的 Engine Safety Unit (ESU)
 */
#ifndef ESU_CONTROLLER_H
#define ESU_CONTROLLER_H

#include "dpu_base.h"

class SafetyLogic;
class SafetySensor;
class EsuConfig;

// ============================================================
// 安全单元控制器
// ============================================================

class EsuController : public DpuBase {
    Q_OBJECT

public:
    /// 构造函数
    /// @param parent Qt 父对象
    explicit EsuController(QObject *parent = nullptr);

    /// 析构函数
    ~EsuController();

    // ===================== DpuBase 纯虚接口实现 =====================

    /// 初始化节点 (加载配置、启动定时器等)
    bool initialize() override;

    /// 初始化节点 (带配置文件路径)
    bool initialize(const QString &configPath);

    /// 处理接收到的 CAN 帧
    void processCanFrame(const CanFrame &frame) override;

    /// 获取本节点 ID (NODE_ESU = 0x01)
    DpuNodeId getNodeId() const override;

    // ===================== 子系统访问 =====================

    /// 获取安全逻辑
    SafetyLogic *safetyLogic() const { return m_safetyLogic; }

    /// 获取安全传感器
    SafetySensor *safetySensor() const { return m_safetySensor; }

    /// 获取配置
    EsuConfig *config() const { return m_config; }

protected slots:
    /// 数据刷新定时器槽 (周期性发送状态和检查安全参数)
    void onDataRefresh() override;

private:
    // ===================== 内部方法 =====================

    /// 连接内部信号
    void connectInternalSignals();

    /// 发送报警数据到CAN总线
    void sendAlarmData(uint16_t alarmId, uint8_t alarmType,
                       uint8_t alarmState, uint8_t cancellable);

    /// 发送降速命令到DGU/MEI
    void sendSlowDownCommand(bool active);

    /// 发送停车命令到DGU/MEI
    void sendShutDownCommand(bool active);

    /// 安全参数检查定时器槽
    void onSafetyCheckTick();

    // ===================== 子系统 =====================
    SafetyLogic  *m_safetyLogic;   ///< 安全保护逻辑
    SafetySensor *m_safetySensor;  ///< 安全传感器接口
    EsuConfig    *m_config;        ///< 配置管理

    // ===================== 定时器 =====================
    QTimer *m_safetyCheckTimer;   ///< 安全参数检查定时器
};

#endif // ESU_CONTROLLER_H
