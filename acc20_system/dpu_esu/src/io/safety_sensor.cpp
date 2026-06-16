/*
 * @file safety_sensor.cpp
 * @brief 安全传感器数据采集接口实现
 *
 * 条件编译:
 *   ACC20_NO_HARDWARE: 使用模拟数据 (Windows开发用)
 *   否则: 从实际硬件接口读取传感器数据
 */
#include "safety_sensor.h"

#include <QDebug>
#include <cmath>

#ifdef ACC20_NO_HARDWARE
// Windows开发模式: 无实际硬件, 使用模拟数据
// 实际部署时由硬件驱动层提供数据
#else
// 实际硬件接口 (预留)
// #include "hw_adc_driver.h"
// #include "hw_dio_driver.h"
#endif

// ============================================================
// 构造/析构
// ============================================================

SafetySensor::SafetySensor(QObject *parent)
    : QObject(parent)
    , m_sampleTimer(new QTimer(this))
    , m_simLubeOilBase(4.0)
    , m_simCoolingWaterBase(70.0)
    , m_simExhaustBase(300.0)
    , m_simOilMistBase(0.1)
    , m_simThrustBearingBase(55.0)
    , m_simUpdateCount(0)
{
    m_updateTimer.start();
}

SafetySensor::~SafetySensor()
{
    if (m_sampleTimer->isActive()) {
        m_sampleTimer->stop();
    }
}

// ============================================================
// 初始化
// ============================================================

bool SafetySensor::initialize()
{
    qDebug() << "[SafetySensor] 初始化安全传感器接口...";

#ifdef ACC20_NO_HARDWARE
    qDebug() << "[SafetySensor] 开发模式: 使用模拟传感器数据";
#else
    qDebug() << "[SafetySensor] 生产模式: 连接硬件传感器接口";
    // TODO: 初始化ADC/DIO硬件驱动
#endif

    // 初始化当前数据为默认值
    m_currentData = SafetySensorData();

    qDebug() << "[SafetySensor] 初始化完成";
    return true;
}

// ============================================================
// 传感器数据更新
// ============================================================

void SafetySensor::updateSensorData()
{
#ifdef ACC20_NO_HARDWARE
    generateSimulatedData();
#else
    readFromHardware();
#endif

    emit dataUpdated(m_currentData);
}

// ============================================================
// 设置模拟数据 (用于测试)
// ============================================================

void SafetySensor::setSimulatedData(const SafetySensorData &data)
{
    m_currentData = data;
    emit dataUpdated(m_currentData);
}

// ============================================================
// 从硬件读取传感器数据 (生产模式)
// ============================================================

void SafetySensor::readFromHardware()
{
#ifdef ACC20_NO_HARDWARE
    // 开发模式下不执行硬件读取
    return;
#else
    // TODO: 实际硬件读取
    // 示例:
    // m_currentData.lubeOilPressure = m_adcDriver->readChannel(ADC_CH_LOBE_OIL);
    // m_currentData.coolingWaterTemp = m_adcDriver->readChannel(ADC_CH_COOLING_WATER);
    // m_currentData.exhaustTemp = m_adcDriver->readChannel(ADC_CH_EXHAUST);
    // m_currentData.oilMistDensity = m_adcDriver->readChannel(ADC_CH_OIL_MIST);
    // m_currentData.thrustBearingTemp = m_adcDriver->readChannel(ADC_CH_THRUST_BEARING);
    // m_currentData.overspeedSwitch = m_dioDriver->readBit(DIO_BIT_OVERSPEED);

    Q_UNUSED(m_currentData) // 避免编译器警告
#endif
}

// ============================================================
// 生成模拟传感器数据 (开发模式)
// ============================================================

void SafetySensor::generateSimulatedData()
{
    m_simUpdateCount++;

    // 模拟传感器噪声 (小幅随机波动)
    double noise = std::sin(m_simUpdateCount * 0.1) * 0.05;

    // 模拟滑油压力: 基准4.0bar, 加小幅波动
    m_currentData.lubeOilPressure = m_simLubeOilBase + noise * 2.0;

    // 模拟冷却水温度: 基准70C, 加小幅波动
    m_currentData.coolingWaterTemp = m_simCoolingWaterBase + noise * 5.0;

    // 模拟排气温度: 基准300C, 加小幅波动
    m_currentData.exhaustTemp = m_simExhaustBase + noise * 20.0;

    // 模拟油雾浓度: 基准0.1mg/L, 加小幅波动
    m_currentData.oilMistDensity = m_simOilMistBase + std::abs(noise) * 0.05;

    // 模拟推力轴承温度: 基准55C, 加小幅波动
    m_currentData.thrustBearingTemp = m_simThrustBearingBase + noise * 3.0;

    // 超速开关: 默认正常
    m_currentData.overspeedSwitch = false;

    // 传感器数据有效
    m_currentData.sensorValid = true;
}
