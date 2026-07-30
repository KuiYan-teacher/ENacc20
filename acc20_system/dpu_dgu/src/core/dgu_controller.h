#ifndef ACC20_DGU_CONTROLLER_H
#define ACC20_DGU_CONTROLLER_H

#include "dpu_base.h"
#include "pid_controller.h"
#include "fuel_actuator.h"
#include "dgu_config.h"
#include "control_authority.h"

// ============================================================
// ACC20 数字调速器DPU控制器
// 继承 DpuBase, 实现 DGU 节点的核心控制逻辑
//
// 职责:
//   - 主机转速 PID 闭环控制 (聚合 PidController)
//   - 燃油执行器驱动 (聚合 FuelActuator)
//   - 接收来自 ACP/MEI 的转速设定值
//   - 接收来自 RPMU 的实际转速反馈
//   - 临界转速回避逻辑
//   - 燃油限制管理
//   - CAN 总线通信 (燃油数据发送、转速设定接收)
// ============================================================

class DguController : public DpuBase {
    Q_OBJECT

public:
    /// 构造函数
    /// @param parent Qt 父对象
    explicit DguController(QObject *parent = nullptr);

    /// 析构函数
    ~DguController();

    // ===================== DpuBase 纯虚接口实现 =====================

    /// 初始化 DGU 节点
    bool initialize() override;
    bool initialize(const QString &configPath);

    /// 处理接收到的 CAN 帧
    void processCanFrame(const CanFrame &frame) override;

    /// 获取节点 ID
    DpuNodeId getNodeId() const override;

    // ===================== 转速控制 =====================

    /// 设置转速设定值
    /// @param rpm 目标转速 (rpm)
    void setRpmSetpoint(int rpm);

    /// 更新实际转速反馈
    /// @param rpm 实际转速 (rpm)
    void updateActualRpm(int rpm);

    /// 获取当前转速设定值
    int rpmSetpoint() const { return m_rpmSetpoint; }

    /// 获取当前实际转速
    int actualRpm() const { return m_actualRpm; }

    /// 获取当前燃油指数
    double fuelIndex() const { return m_fuelIndex; }

    // ===================== 燃油限制管理 =====================

    /// 设置故障降速限制
    /// @param rpm 降速限制转速 (rpm)
    void setSlowDownLimit(int rpm);

    /// 设置轮机长限制
    /// @param rpm 轮机长限制转速 (rpm)
    void setChiefEngineerLimit(int rpm);

    /// 设置手动限制
    /// @param rpm 手动限制转速 (rpm)
    void setManualLimit(int rpm);

    /// 清除所有燃油限制
    void clearAllLimits();

    /// 紧急停车
    void emergencyStop();

    // ===================== 模式控制 =====================

    /// 切换手动模式
    /// @param manual true=手动, false=自动
    void setManualMode(bool manual);

    /// 设置手动输出
    /// @param output 手动燃油指数 (0~100%)
    void setManualOutput(double output);

    // ===================== 子对象访问 =====================

    PidController *pidController() const { return m_pid; }
    FuelActuator *fuelActuator() const { return m_actuator; }
    DguConfig *config() const { return m_config; }

protected:
    /// 数据刷新定时器槽 — PID 控制循环
    void onDataRefresh() override;

private slots:
    /// PID 输出变化槽
    void onPidOutputChanged(double output);

    /// 燃油指数变化槽
    void onFuelIndexChanged(double index);

private:
    /// 临界转速回避处理
    /// @param setpoint 原始设定转速
    /// @return 回避后的设定转速
    int applyCriticalRpmAvoidance(int setpoint) const;

    /// 综合燃油限制计算
    /// @param rpm 目标转速
    /// @return 燃油限制值 (0~100%, 100=无限制)
    double calculateFuelLimit(int rpm) const;

    /// 发送燃油数据到 CAN 总线
    void sendFuelData();

    // ---- 聚合子对象 ----
    PidController *m_pid;       ///< PID 控制器
    FuelActuator *m_actuator; ///< 燃油执行器
    DguConfig     *m_config;   ///< 配置管理
    ControlAuthorityManager *m_authority; ///< 控制权与命令来源校验

    // ---- 转速数据 ----
    int m_rpmSetpoint;         ///< 转速设定值 (rpm)
    int m_actualRpm;           ///< 实际转速 (rpm)
    double m_fuelIndex;        ///< 当前燃油指数

    // ---- 限制值 ----
    int m_slowDownLimitRpm;    ///< 故障降速限制 (rpm)
    int m_chiefEngineerLimitRpm; ///< 轮机长限制 (rpm)
    int m_manualLimitRpm;      ///< 手动限制 (rpm)
    bool m_slowDownActive;     ///< 故障降速激活
    bool m_chiefEngineerLimitActive; ///< 轮机长限制激活
    bool m_manualLimitActive;  ///< 手动限制激活
};

#endif // ACC20_DGU_CONTROLLER_H
