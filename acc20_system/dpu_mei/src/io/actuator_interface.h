#ifndef ACC20_ACTUATOR_INTERFACE_H
#define ACC20_ACTUATOR_INTERFACE_H

#include <QObject>

// ============================================================
// ACC20 主机接口DPU — 执行机构接口
// 负责驱动电磁阀、燃油泵等执行机构
// 包括: 起动电磁阀、停车电磁阀、正车换向阀、
//       倒车换向阀、燃油泵给油/断油控制等
//
// 条件编译:
//   定义 ACC20_NO_HARDWARE 时使用模拟输出 (Windows开发用)
//   未定义时使用实际硬件 IO
// ============================================================

class ActuatorInterface : public QObject {
    Q_OBJECT

public:
    /// 构造函数
    /// @param parent Qt 父对象
    explicit ActuatorInterface(QObject *parent = nullptr);

    /// 初始化执行机构接口
    bool initialize();

    // ===================== 电磁阀控制 =====================

    /// 起动电磁阀控制
    /// @param active true=打开 (起动), false=关闭
    void setStartValve(bool active);

    /// 停车电磁阀控制
    /// @param active true=停车 (断油), false=释放
    void setStopValve(bool active);

    /// 正车换向阀控制
    /// @param active true=正车换向, false=释放
    void setAheadReversingValve(bool active);

    /// 倒车换向阀控制
    /// @param active true=倒车换向, false=释放
    void setAsternReversingValve(bool active);

    // ===================== 燃油泵控制 =====================

    /// 燃油泵给油/断油控制
    /// @param fuelOn true=给油, false=断油
    void setFuelControl(bool fuelOn);

    // ===================== 状态查询 =====================

    bool startValveActive() const { return m_startValveActive; }
    bool stopValveActive() const { return m_stopValveActive; }
    bool aheadReversingValveActive() const { return m_aheadReversingValveActive; }
    bool asternReversingValveActive() const { return m_asternReversingValveActive; }
    bool fuelControlOn() const { return m_fuelControlOn; }

    /// 紧急停车 — 关闭所有输出
    void emergencyStop();

    /// 复位所有输出
    void resetAll();

signals:
    /// 执行机构状态变化信号
    /// @param actuatorId 执行机构标识
    /// @param active     当前状态
    void actuatorChanged(int actuatorId, bool active);

private:
    /// 写入硬件输出 (实际硬件 IO)
    void writeOutput(int channel, bool value);

    // ---- 电磁阀状态 ----
    bool m_startValveActive;           ///< 起动电磁阀
    bool m_stopValveActive;            ///< 停车电磁阀
    bool m_aheadReversingValveActive;  ///< 正车换向阀
    bool m_asternReversingValveActive; ///< 倒车换向阀

    // ---- 燃油控制 ----
    bool m_fuelControlOn;              ///< 燃油泵给油
};

#endif // ACC20_ACTUATOR_INTERFACE_H
