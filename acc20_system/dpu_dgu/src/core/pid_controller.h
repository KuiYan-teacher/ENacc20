#ifndef ACC20_PID_CONTROLLER_H
#define ACC20_PID_CONTROLLER_H

#include <QObject>
#include <QTimer>

// ============================================================
// ACC20 数字调速器DPU — PID 控制器
// 标准位置式 PID 控制器, 用于主机转速闭环控制
//
// 特性:
//   - Kp, Ki, Kd 参数可配置
//   - Anti-windup 积分限幅
//   - 微分滤波 (低通滤波)
//   - 输出限幅 (0~100%)
//   - 手动/自动模式切换
//   - 采样周期可配置 (默认 50ms)
// ============================================================

class PidController : public QObject {
    Q_OBJECT

public:
    /// 构造函数
    /// @param parent Qt 父对象
    explicit PidController(QObject *parent = nullptr);

    // ===================== PID 参数设置 =====================

    /// 设置 PID 增益
    /// @param kp 比例增益
    /// @param ki 积分增益
    /// @param kd 微分增益
    void setGains(double kp, double ki, double kd);

    /// 设置输出限幅
    /// @param min 最小输出
    /// @param max 最大输出
    void setOutputLimits(double min, double max);

    /// 设置采样周期
    /// @param ms 采样周期 (毫秒)
    void setSampleTime(double ms);

    /// 设置积分限幅 (anti-windup)
    /// @param limit 积分项最大绝对值
    void setIntegralLimit(double limit);

    /// 设置微分滤波系数 (0~1, 越小滤波越强)
    /// @param alpha 滤波系数 (默认 0.1)
    void setDerivativeFilterAlpha(double alpha);

    // ===================== 控制计算 =====================

    /// 计算 PID 输出
    /// @param setpoint  设定值 (目标转速, rpm)
    /// @param feedback  反馈值 (实际转速, rpm)
    /// @return 控制输出 (燃油指数, 0~100%)
    double compute(double setpoint, double feedback);

    /// 重置 PID 状态 (积分项、微分项清零)
    void reset();

    // ===================== 模式控制 =====================

    /// 设置手动/自动模式
    /// @param manual true=手动模式, false=自动模式
    void setManualMode(bool manual);

    /// 是否手动模式
    bool isManualMode() const { return m_manualMode; }

    /// 设置手动输出值 (手动模式下有效)
    /// @param output 手动输出值 (0~100%)
    void setManualOutput(double output);

    // ===================== 状态查询 =====================

    /// 获取当前输出值
    double output() const { return m_output; }

    /// 获取比例项
    double proportionalTerm() const { return m_pTerm; }

    /// 获取积分项
    double integralTerm() const { return m_iTerm; }

    /// 获取微分项
    double derivativeTerm() const { return m_dTerm; }

    /// 获取设定值
    double setpoint() const { return m_setpoint; }

    /// 获取反馈值
    double feedback() const { return m_feedback; }

signals:
    /// 输出更新信号
    /// @param output 当前输出值
    void outputChanged(double output);

    /// 模式变化信号
    /// @param manual true=手动, false=自动
    void modeChanged(bool manual);

private:
    // ---- PID 增益 ----
    double m_kp;          ///< 比例增益
    double m_ki;          ///< 积分增益
    double m_kd;          ///< 微分增益

    // ---- PID 状态 ----
    double m_integral;     ///< 积分累积
    double m_prevError;    ///< 上一次误差
    double m_prevFeedback; ///< 上一次反馈值 (用于微分项计算)

    // ---- 输出 ----
    double m_output;       ///< 当前输出
    double m_pTerm;        ///< 比例项
    double m_iTerm;        ///< 积分项
    double m_dTerm;        ///< 微分项

    // ---- 限幅 ----
    double m_outputMin;    ///< 输出下限
    double m_outputMax;    ///< 输出上限
    double m_integralLimit; ///< 积分限幅

    // ---- 参数 ----
    double m_sampleTime;           ///< 采样周期 (ms)
    double m_derivativeFilterAlpha; ///< 微分滤波系数

    // ---- 模式 ----
    bool   m_manualMode;  ///< 手动模式标志
    double m_manualOutput; ///< 手动输出值

    // ---- 当前值 ----
    double m_setpoint;     ///< 设定值
    double m_feedback;     ///< 反馈值
};

#endif // ACC20_PID_CONTROLLER_H
