#ifndef ACC20_MEI_CONTROLLER_H
#define ACC20_MEI_CONTROLLER_H

#include "dpu_base.h"
#include "engine_logic.h"
#include "sensor_interface.h"
#include "actuator_interface.h"
#include "mei_config.h"
#include "control_authority.h"

// ============================================================
// ACC20 主机接口DPU控制器
// 继承 DpuBase, 实现 MEI 节点的核心控制逻辑
//
// 职责:
//   - 主机遥控逻辑核心 (聚合 EngineLogic)
//   - 传感器数据采集 (聚合 SensorInterface)
//   - 执行机构驱动 (聚合 ActuatorInterface)
//   - CAN 总线通信 (压力数据发送、控制命令接收)
//   - 控制权管理 (机旁级别)
// ============================================================

class MeiController : public DpuBase {
    Q_OBJECT

public:
    /// 构造函数
    /// @param parent Qt 父对象
    explicit MeiController(QObject *parent = nullptr);

    /// 析构函数
    ~MeiController();

    // ===================== DpuBase 纯虚接口实现 =====================

    /// 初始化 MEI 节点
    bool initialize() override;
    bool initialize(const QString &configPath);

    /// 处理接收到的 CAN 帧
    void processCanFrame(const CanFrame &frame) override;

    /// 获取节点 ID
    DpuNodeId getNodeId() const override;

    // ===================== 主机控制方法 =====================

    /// 起动主机
    void engineStart();

    /// 停车
    void engineStop();

    /// 换向到正车
    void engineAhead();

    /// 换向到倒车
    void engineAstern();

    /// 紧急停车
    void engineEmergencyStop();

    /// 复位
    void engineReset();

    // ===================== 子对象访问 =====================

    EngineLogic *engineLogic() const { return m_engineLogic; }
    SensorInterface *sensorInterface() const { return m_sensor; }
    ActuatorInterface *actuatorInterface() const { return m_actuator; }
    MeiConfig *config() const { return m_config; }

protected:
    /// 数据刷新定时器槽 — 周期发送传感器数据
    void onDataRefresh() override;

private slots:
    /// 传感器数据更新槽
    void onSensorDataUpdated();

    /// 执行机构命令槽 (来自 EngineLogic)
    void onActuatorCommand(const QString &command, bool active);

    /// 运行状态变化槽
    void onRunStateChanged(EngineRunState newState);

    /// 方向变化槽
    void onDirectionChanged(EngineDirection newDir);

    /// 起动失败槽
    void onStartFailed(StartFailReason reason);

private:
    /// 发送压力数据到 CAN 总线
    void sendPressureData();

    /// 发送报警数据到 CAN 总线
    void sendAlarmData(uint16_t alarmId, uint8_t alarmType,
                        const QString &message);

    // ---- 聚合子对象 ----
    EngineLogic     *m_engineLogic;    ///< 主机遥控逻辑
    SensorInterface *m_sensor;         ///< 传感器接口
    ActuatorInterface *m_actuator;     ///< 执行机构接口
    MeiConfig       *m_config;         ///< 配置管理
    ControlAuthorityManager *m_authority; ///< 控制权与命令来源校验
};

#endif // ACC20_MEI_CONTROLLER_H
