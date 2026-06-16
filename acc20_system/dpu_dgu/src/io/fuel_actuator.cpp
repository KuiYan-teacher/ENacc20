#include "fuel_actuator.h"
#include <QDebug>
#include <cmath>

// ============================================================
// ACC20 数字调速器DPU — 燃油执行器接口实现
// ============================================================

FuelActuator::FuelActuator(QObject *parent)
    : QObject(parent)
    , m_fuelIndex(0.0)
    , m_rackPosition(0.0)
    , m_fuelLimitActive(false)
    , m_fuelLimit(100.0)
{
}

bool FuelActuator::initialize()
{
    qDebug() << "[DGU-FuelActuator] 初始化燃油执行器...";

#ifdef ACC20_NO_HARDWARE
    qDebug() << "[DGU-FuelActuator] 使用模拟输出模式 (ACC20_NO_HARDWARE)";
#else
    qDebug() << "[DGU-FuelActuator] 使用实际硬件 IO";
#endif

    reset();
    return true;
}

void FuelActuator::setFuelIndex(double fuelIndex)
{
    // 限幅到 0~100%
    double clamped = fuelIndex;
    if (clamped < 0.0) clamped = 0.0;
    if (clamped > 100.0) clamped = 100.0;

    // 应用燃油限制
    if (m_fuelLimitActive && clamped > m_fuelLimit) {
        clamped = m_fuelLimit;
    }

    if (std::fabs(m_fuelIndex - clamped) > 0.01) {
        m_fuelIndex = clamped;
        m_rackPosition = clamped;  // 理想情况下齿条位置 = 设定值
        writeOutput(clamped);
        emit fuelIndexChanged(clamped);
    }
}

void FuelActuator::emergencyFuelCut()
{
    qDebug() << "[DGU-FuelActuator] *** 紧急断油 ***";
    m_fuelIndex = 0.0;
    m_rackPosition = 0.0;
    writeOutput(0.0);
    emit fuelIndexChanged(0.0);
}

void FuelActuator::reset()
{
    qDebug() << "[DGU-FuelActuator] 复位执行器";
    m_fuelIndex = 0.0;
    m_rackPosition = 0.0;
    m_fuelLimitActive = false;
    m_fuelLimit = 100.0;
    writeOutput(0.0);
}

void FuelActuator::setFuelLimit(double limit)
{
    double clamped = limit;
    if (clamped < 0.0) clamped = 0.0;
    if (clamped > 100.0) clamped = 100.0;

    if (m_fuelLimit != clamped || !m_fuelLimitActive) {
        m_fuelLimit = clamped;
        m_fuelLimitActive = true;
        emit fuelLimitChanged(true, clamped);
        qDebug() << "[DGU-FuelActuator] 燃油限制激活:" << clamped << "%";

        // 如果当前输出超过限制, 立即降低
        if (m_fuelIndex > m_fuelLimit) {
            setFuelIndex(m_fuelLimit);
        }
    }
}

void FuelActuator::clearFuelLimit()
{
    if (m_fuelLimitActive) {
        m_fuelLimitActive = false;
        m_fuelLimit = 100.0;
        emit fuelLimitChanged(false, 100.0);
        qDebug() << "[DGU-FuelActuator] 燃油限制已清除";
    }
}

void FuelActuator::writeOutput(double value)
{
#ifdef ACC20_NO_HARDWARE
    // 桩模式: 仅打印日志
    Q_UNUSED(value)
#else
    // TODO: 实际硬件 IO 写入
    // 写入 DAC 通道控制油门齿条伺服电机
    // writeDacChannel(DAC_FUEL_RACK, value);
#endif
}
