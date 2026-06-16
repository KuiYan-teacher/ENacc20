#include "sensor_interface.h"
#include <QDebug>

// ============================================================
// ACC20 主机接口DPU — 传感器接口实现
// ============================================================

SensorInterface::SensorInterface(QObject *parent)
    : QObject(parent)
    , m_startAirPressure(30.0f)     // 默认 30 bar
    , m_scavengePressure(0.0f)
    , m_coolingWaterTemp(60.0f)     // 默认 60 deg C
    , m_lubeOilPressure(4.0f)       // 默认 4 bar
    , m_exhaustTemp(300.0f)         // 默认 300 deg C
    , m_turningGearDisengaged(true) // 默认脱开 (可起动)
    , m_overspeedSwitch(false)
    , m_oilMistDetector(false)
    , m_engineRunning(false)
    , m_actualRpm(0)
    , m_simCounter(0)
{
}

bool SensorInterface::initialize()
{
    qDebug() << "[MEI-Sensor] 初始化传感器接口...";

#ifdef ACC20_NO_HARDWARE
    qDebug() << "[MEI-Sensor] 使用模拟数据模式 (ACC20_NO_HARDWARE)";
#else
    qDebug() << "[MEI-Sensor] 使用实际硬件 IO";
#endif

    return true;
}

void SensorInterface::update()
{
#ifdef ACC20_NO_HARDWARE
    updateSimulatedData();
#else
    readAnalogInputs();
    readDigitalInputs();
#endif

    m_simCounter++;
    emit sensorDataUpdated();
}

void SensorInterface::readAnalogInputs()
{
    // TODO: 实际硬件 IO 读取
    // 通过 ADC 通道读取各模拟量传感器
    // m_startAirPressure = readAdcChannel(ADC_START_AIR);
    // m_scavengePressure = readAdcChannel(ADC_SCAVENGE);
    // ...
    Q_UNUSED(m_startAirPressure)
}

void SensorInterface::readDigitalInputs()
{
    // TODO: 实际硬件 IO 读取
    // 通过 GPIO 通道读取各开关量
    // m_turningGearDisengaged = readGpioPin(GPIO_TURNING_GEAR);
    // m_overspeedSwitch = readGpioPin(GPIO_OVERSPEED);
    // ...
    Q_UNUSED(m_turningGearDisengaged)
}

void SensorInterface::updateSimulatedData()
{
    // 仿真模式: 数据保持不变, 由外部通过 setXxx() 方法设置
    // 此处可添加随机波动模拟真实传感器噪声
}

// ===================== 模拟输入 (供测试/仿真) =====================

void SensorInterface::setStartAirPressure(float bar)
{
    m_startAirPressure = bar;
}

void SensorInterface::setScavengePressure(float bar)
{
    m_scavengePressure = bar;
}

void SensorInterface::setCoolingWaterTemp(float temp)
{
    m_coolingWaterTemp = temp;
}

void SensorInterface::setLubeOilPressure(float bar)
{
    m_lubeOilPressure = bar;
}

void SensorInterface::setExhaustTemp(float temp)
{
    m_exhaustTemp = temp;
}

void SensorInterface::setTurningGearDisengaged(bool disengaged)
{
    if (m_turningGearDisengaged != disengaged) {
        m_turningGearDisengaged = disengaged;
        emit digitalInputChanged(0, disengaged);
        qDebug() << "[MEI-Sensor] 盘车机状态:"
                 << (disengaged ? "脱开" : "啮合");
    }
}

void SensorInterface::setOverspeedSwitch(bool active)
{
    if (m_overspeedSwitch != active) {
        m_overspeedSwitch = active;
        emit digitalInputChanged(1, active);
        if (active) {
            qDebug() << "[MEI-Sensor] 超速开关触发!";
        }
    }
}

void SensorInterface::setOilMistDetector(bool active)
{
    if (m_oilMistDetector != active) {
        m_oilMistDetector = active;
        emit digitalInputChanged(2, active);
        if (active) {
            qDebug() << "[MEI-Sensor] 油雾探测器报警!";
        }
    }
}

void SensorInterface::setEngineRunning(bool running)
{
    if (m_engineRunning != running) {
        m_engineRunning = running;
        emit digitalInputChanged(3, running);
        qDebug() << "[MEI-Sensor] 主机运转信号:"
                 << (running ? "运转中" : "已停车");
    }
}

void SensorInterface::setActualRpm(int rpm)
{
    m_actualRpm = rpm;
}
