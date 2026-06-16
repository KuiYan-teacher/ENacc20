#include "pid_controller.h"
#include <QDebug>
#include <cmath>

// ============================================================
// ACC20 数字调速器DPU — PID 控制器实现
// ============================================================

PidController::PidController(QObject *parent)
    : QObject(parent)
    , m_kp(1.5)
    , m_ki(0.05)
    , m_kd(0.1)
    , m_integral(0.0)
    , m_prevError(0.0)
    , m_prevFeedback(0.0)
    , m_output(0.0)
    , m_pTerm(0.0)
    , m_iTerm(0.0)
    , m_dTerm(0.0)
    , m_outputMin(0.0)
    , m_outputMax(100.0)
    , m_integralLimit(50.0)
    , m_sampleTime(50.0)
    , m_derivativeFilterAlpha(0.1)
    , m_manualMode(false)
    , m_manualOutput(0.0)
    , m_setpoint(0.0)
    , m_feedback(0.0)
{
}

// ===================== PID 参数设置 =====================

void PidController::setGains(double kp, double ki, double kd)
{
    m_kp = kp;
    m_ki = ki;
    m_kd = kd;
    qDebug() << "[PID] 参数更新: Kp=" << kp << "Ki=" << ki << "Kd=" << kd;
}

void PidController::setOutputLimits(double min, double max)
{
    m_outputMin = min;
    m_outputMax = max;
}

void PidController::setSampleTime(double ms)
{
    m_sampleTime = ms;
}

void PidController::setIntegralLimit(double limit)
{
    m_integralLimit = limit;
}

void PidController::setDerivativeFilterAlpha(double alpha)
{
    m_derivativeFilterAlpha = alpha;
}

// ===================== 模式控制 =====================

void PidController::setManualMode(bool manual)
{
    if (m_manualMode != manual) {
        m_manualMode = manual;
        if (manual) {
            // 切换到手动模式, 使用手动输出值
            m_output = m_manualOutput;
        } else {
            // 切换到自动模式, 重置积分项避免扰动
            m_integral = 0.0;
            m_prevError = m_setpoint - m_feedback;
        }
        qDebug() << "[PID] 模式切换:" << (manual ? "手动" : "自动");
        emit modeChanged(manual);
        emit outputChanged(m_output);
    }
}

void PidController::setManualOutput(double output)
{
    m_manualOutput = output;
    if (m_manualMode) {
        // 限幅
        if (m_manualOutput < m_outputMin) m_manualOutput = m_outputMin;
        if (m_manualOutput > m_outputMax) m_manualOutput = m_outputMax;
        m_output = m_manualOutput;
        emit outputChanged(m_output);
    }
}

// ===================== PID 计算 =====================

double PidController::compute(double setpoint, double feedback)
{
    m_setpoint = setpoint;
    m_feedback = feedback;

    // 手动模式下不计算 PID
    if (m_manualMode) {
        return m_output;
    }

    double error = setpoint - feedback;
    double dt = m_sampleTime / 1000.0;

    // ---- 比例项 ----
    m_pTerm = m_kp * error;

    // ---- 积分项 (带 anti-windup 限幅) ----
    m_integral += error * dt;
    if (m_integral > m_integralLimit) {
        m_integral = m_integralLimit;
    } else if (m_integral < -m_integralLimit) {
        m_integral = -m_integralLimit;
    }
    m_iTerm = m_ki * m_integral;

    // ---- 微分项 (带低通滤波, 使用反馈微分避免设定值突变) ----
    // 使用反馈值微分 (微分先行), 避免设定值突变导致的微分尖峰
    double rawDerivative = -(feedback - m_prevFeedback) / dt;
    // 一阶低通滤波
    m_dTerm = m_derivativeFilterAlpha * rawDerivative
            + (1.0 - m_derivativeFilterAlpha) * m_dTerm;
    m_dTerm *= m_kd;

    // 保存上一次值
    m_prevError = error;
    m_prevFeedback = feedback;

    // ---- 总输出 ----
    m_output = m_pTerm + m_iTerm + m_dTerm;

    // ---- 输出限幅 ----
    if (m_output > m_outputMax) {
        m_output = m_outputMax;
    } else if (m_output < m_outputMin) {
        m_output = m_outputMin;
    }

    emit outputChanged(m_output);
    return m_output;
}

void PidController::reset()
{
    m_integral = 0.0;
    m_prevError = 0.0;
    m_prevFeedback = 0.0;
    m_output = 0.0;
    m_pTerm = 0.0;
    m_iTerm = 0.0;
    m_dTerm = 0.0;
    qDebug() << "[PID] 控制器已复位";
}
