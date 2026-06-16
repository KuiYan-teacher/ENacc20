/*
 * @file rpmu_controller.h
 * @brief 转速检测控制器
 *
 * 转速检测DPU的核心控制器，继承自DpuBase（来自common/dpu_base.h）
 * 聚合: RpmCalculator, RpmSensor, RpmuConfig
 * 负责处理CAN消息、转速采集、转速计算、数据发送
 *
 * 节点ID: NODE_RPMU1 (0x02) 或 NODE_RPMU2 (0x03) (通过配置选择)
 * 双冗余设计(RPMU1和RPMU2)
 *
 * 对标 Kongsberg ACC20 系统的 RPM Detector Unit (RPMU)
 */
#ifndef RPMU_CONTROLLER_H
#define RPMU_CONTROLLER_H

#include "dpu_base.h"

class RpmCalculator;
class RpmSensor;
class RpmuConfig;

// ============================================================
// 转速检测控制器
// ============================================================

class RpmuController : public DpuBase {
    Q_OBJECT

public:
    /// 构造函数
    /// @param parent Qt 父对象
    explicit RpmuController(QObject *parent = nullptr);

    /// 析构函数
    ~RpmuController();

    // ===================== DpuBase 纯虚接口实现 =====================

    /// 初始化节点 (加载配置、启动定时器等)
    bool initialize() override;

    /// 初始化节点 (带配置文件路径)
    bool initialize(const QString &configPath);

    /// 处理接收到的 CAN 帧
    void processCanFrame(const CanFrame &frame) override;

    /// 获取本节点 ID (根据配置返回 NODE_RPMU1 或 NODE_RPMU2)
    DpuNodeId getNodeId() const override;

    // ===================== 子系统访问 =====================

    /// 获取转速计算模块
    RpmCalculator *rpmCalculator() const { return m_rpmCalculator; }

    /// 获取转速传感器
    RpmSensor *rpmSensor() const { return m_rpmSensor; }

    /// 获取配置
    RpmuConfig *config() const { return m_config; }

protected slots:
    /// 数据刷新定时器槽 (周期性发送转速数据)
    void onDataRefresh() override;

private:
    // ===================== 内部方法 =====================

    /// 连接内部信号
    void connectInternalSignals();

    /// 发送转速数据到CAN总线
    void sendRpmData();

    /// 转速采样定时器槽
    void onRpmSampleTick();

    // ===================== 子系统 =====================
    RpmCalculator *m_rpmCalculator;  ///< 转速计算模块
    RpmSensor    *m_rpmSensor;      ///< 转速传感器接口
    RpmuConfig   *m_config;          ///< 配置管理

    // ===================== 定时器 =====================
    QTimer *m_rpmSampleTimer;        ///< 转速采样定时器

    // ===================== 状态 =====================
    DpuNodeId m_actualNodeId;        ///< 实际节点ID (配置后确定)
};

#endif // RPMU_CONTROLLER_H
