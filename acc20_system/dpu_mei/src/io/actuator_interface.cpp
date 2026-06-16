#include "actuator_interface.h"
#include <QDebug>

// ============================================================
// ACC20 主机接口DPU — 执行机构接口实现
// ============================================================

ActuatorInterface::ActuatorInterface(QObject *parent)
    : QObject(parent)
    , m_startValveActive(false)
    , m_stopValveActive(false)
    , m_aheadReversingValveActive(false)
    , m_asternReversingValveActive(false)
    , m_fuelControlOn(false)
{
}

bool ActuatorInterface::initialize()
{
    qDebug() << "[MEI-Actuator] 初始化执行机构接口...";

#ifdef ACC20_NO_HARDWARE
    qDebug() << "[MEI-Actuator] 使用模拟输出模式 (ACC20_NO_HARDWARE)";
#else
    qDebug() << "[MEI-Actuator] 使用实际硬件 IO";
#endif

    resetAll();
    return true;
}

void ActuatorInterface::setStartValve(bool active)
{
    if (m_startValveActive != active) {
        m_startValveActive = active;
        writeOutput(0, active);
        emit actuatorChanged(0, active);
        qDebug() << "[MEI-Actuator] 起动电磁阀:" << (active ? "打开" : "关闭");
    }
}

void ActuatorInterface::setStopValve(bool active)
{
    if (m_stopValveActive != active) {
        m_stopValveActive = active;
        writeOutput(1, active);
        emit actuatorChanged(1, active);
        qDebug() << "[MEI-Actuator] 停车电磁阀:" << (active ? "动作(停车)" : "释放");
    }
}

void ActuatorInterface::setAheadReversingValve(bool active)
{
    if (m_aheadReversingValveActive != active) {
        m_aheadReversingValveActive = active;
        writeOutput(2, active);
        emit actuatorChanged(2, active);
        qDebug() << "[MEI-Actuator] 正车换向阀:" << (active ? "动作" : "释放");
    }
}

void ActuatorInterface::setAsternReversingValve(bool active)
{
    if (m_asternReversingValveActive != active) {
        m_asternReversingValveActive = active;
        writeOutput(3, active);
        emit actuatorChanged(3, active);
        qDebug() << "[MEI-Actuator] 倒车换向阀:" << (active ? "动作" : "释放");
    }
}

void ActuatorInterface::setFuelControl(bool fuelOn)
{
    if (m_fuelControlOn != fuelOn) {
        m_fuelControlOn = fuelOn;
        writeOutput(4, fuelOn);
        emit actuatorChanged(4, fuelOn);
        qDebug() << "[MEI-Actuator] 燃油控制:" << (fuelOn ? "给油" : "断油");
    }
}

void ActuatorInterface::emergencyStop()
{
    qDebug() << "[MEI-Actuator] *** 紧急停车 ***";

    // 关闭起动阀
    setStartValve(false);
    // 停车阀动作 (断油)
    setStopValve(true);
    // 释放换向阀
    setAheadReversingValve(false);
    setAsternReversingValve(false);
    // 断油
    setFuelControl(false);
}

void ActuatorInterface::resetAll()
{
    qDebug() << "[MEI-Actuator] 复位所有执行机构";

    m_startValveActive = false;
    m_stopValveActive = false;
    m_aheadReversingValveActive = false;
    m_asternReversingValveActive = false;
    m_fuelControlOn = false;

    // 写入所有通道
    for (int i = 0; i < 5; i++) {
        writeOutput(i, false);
    }
}

void ActuatorInterface::writeOutput(int channel, bool value)
{
#ifdef ACC20_NO_HARDWARE
    // 桩模式: 仅打印日志
    // qDebug() << "[MEI-Actuator-Stub] CH" << channel << "=" << value;
    Q_UNUSED(channel)
    Q_UNUSED(value)
#else
    // TODO: 实际硬件 IO 写入
    // writeGpioPin(channel, value);
#endif
}
