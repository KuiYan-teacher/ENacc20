/*
 * @file rpm_sensor.cpp
 * @brief 转速传感器接口实现
 *
 * 条件编译:
 *   ACC20_NO_HARDWARE: 使用模拟数据 (Windows开发用)
 *   否则: 从实际硬件接口读取转速传感器数据
 */
#include "rpm_sensor.h"

#include <QDebug>
#include <cmath>

#ifdef ACC20_NO_HARDWARE
// Windows开发模式: 无实际硬件, 使用模拟数据
#else
// 实际硬件接口 (预留)
// #include "hw_encoder_driver.h"
#endif

// ============================================================
// 构造/析构
// ============================================================

RpmSensor::RpmSensor(QObject *parent)
    : QObject(parent)
    , m_sampleTimer(new QTimer(this))
    , m_pulsesPerRev(60)
    , m_directionDetect(true)
    , m_simRpm(0)
    , m_simUpdateCount(0)
    , m_lastPulseCount(0)
{
    m_sampleTimerAcc.start();
}

RpmSensor::~RpmSensor()
{
    if (m_sampleTimer->isActive()) {
        m_sampleTimer->stop();
    }
}

// ============================================================
// 初始化
// ============================================================

bool RpmSensor::initialize(int pulsesPerRev, bool directionDetect)
{
    qDebug() << "[RpmSensor] 初始化转速传感器接口...";

    m_pulsesPerRev = pulsesPerRev;
    m_directionDetect = directionDetect;

#ifdef ACC20_NO_HARDWARE
    qDebug() << "[RpmSensor] 开发模式: 使用模拟传感器数据"
             << "每转脉冲=" << m_pulsesPerRev
             << "方向检测=" << (m_directionDetect ? "启用" : "禁用");
#else
    qDebug() << "[RpmSensor] 生产模式: 连接硬件传感器接口"
             << "每转脉冲=" << m_pulsesPerRev
             << "方向检测=" << (m_directionDetect ? "启用" : "禁用");
    // TODO: 初始化编码器硬件驱动
#endif

    // 初始化当前数据
    m_currentData = RpmSensorData();

    qDebug() << "[RpmSensor] 初始化完成";
    return true;
}

// ============================================================
// 传感器数据更新
// ============================================================

void RpmSensor::updateSensorData()
{
#ifdef ACC20_NO_HARDWARE
    generateSimulatedData();
#else
    readFromHardware();
#endif

    // 更新时间戳
    m_currentData.timestamp = m_sampleTimerAcc.elapsed();

    // 转速突变检测
    if (m_lastPulseCount > 0 && m_currentData.pulseCount > 0) {
        int diff = qAbs(m_currentData.pulseCount - m_lastPulseCount);
        // 如果脉冲数变化超过50%, 触发突变报警
        if (diff > m_lastPulseCount / 2) {
            emit suddenChangeDetected(m_lastPulseCount, m_currentData.pulseCount);
        }
    }
    m_lastPulseCount = m_currentData.pulseCount;

    emit pulseCountUpdated(m_currentData.pulseCount, m_currentData.direction);
}

// ============================================================
// 设置模拟数据 (用于测试)
// ============================================================

void RpmSensor::setSimulatedRpm(int rpm)
{
    m_simRpm = rpm;
}

void RpmSensor::setSimulatedPulseCount(int count, int dir)
{
    m_currentData.pulseCount = count;
    m_currentData.direction = dir;
    m_currentData.sensorAValid = true;
    m_currentData.sensorBValid = true;
    emit pulseCountUpdated(count, dir);
}

// ============================================================
// 重置脉冲计数器
// ============================================================

void RpmSensor::resetPulseCounter()
{
    m_currentData.pulseCount = 0;
    m_lastPulseCount = 0;
}

// ============================================================
// 从硬件读取脉冲计数 (生产模式)
// ============================================================

void RpmSensor::readFromHardware()
{
#ifdef ACC20_NO_HARDWARE
    // 开发模式下不执行硬件读取
    return;
#else
    // TODO: 实际硬件读取
    // 示例:
    // m_currentData.pulseCount = m_encoderDriver->readPulseCount();
    // if (m_directionDetect) {
    //     m_currentData.direction = m_encoderDriver->readDirection();
    // }
    Q_UNUSED(m_currentData)
#endif
}

// ============================================================
// 生成模拟脉冲数据 (开发模式)
// ============================================================

void RpmSensor::generateSimulatedData()
{
    m_simUpdateCount++;

    // 模拟转速: 基于m_simRpm计算脉冲数
    // 脉冲数 = (rpm * pulsesPerRev * samplePeriod) / (60 * 1000)
    // 采样周期假设为100ms
    int samplePeriodMs = 100;
    double pulsesPerSample = static_cast<double>(m_simRpm) * m_pulsesPerRev
                              * samplePeriodMs / (60.0 * 1000.0);

    // 添加小幅随机噪声
    double noise = std::sin(m_simUpdateCount * 0.2) * 0.5;
    pulsesPerSample += noise;

    m_currentData.pulseCount = qMax(0, static_cast<int>(pulsesPerSample));

    // 模拟方向
    if (m_simRpm > 5) {
        m_currentData.direction = 1;   ///< 正车
    } else if (m_simRpm < -5) {
        m_currentData.direction = -1;  ///< 倒车
    } else {
        m_currentData.direction = 0;   ///< 停车
    }

    // 传感器状态
    m_currentData.sensorAValid = true;
    m_currentData.sensorBValid = m_directionDetect ? true : true;
}
