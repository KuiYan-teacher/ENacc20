/*
 * @file rpm_calculator.cpp
 * @brief 转速计算模块实现
 *
 * 实现主机转速的计算和滤波
 * 频率测量法: RPM = (脉冲计数 / 每转脉冲数) * (60000 / 采样周期ms)
 * 一阶低通滤波: Y(n) = alpha * X(n) + (1 - alpha) * Y(n-1)
 */
#include "rpm_calculator.h"

#include <QDebug>
#include <cmath>

// ============================================================
// 构造/析构
// ============================================================

RpmCalculator::RpmCalculator(QObject *parent)
    : QObject(parent)
    , m_pulsesPerRev(60)
    , m_samplePeriodMs(100)
    , m_filterAlpha(0.3)
    , m_suddenChangeThreshold(50)
    , m_lastFilteredRpm(0)
    , m_lastRawRpm(0)
    , m_firstSample(true)
{
    m_sampleTimer.start();
}

RpmCalculator::~RpmCalculator()
{
}

// ============================================================
// 初始化
// ============================================================

void RpmCalculator::initialize(int pulsesPerRev, int samplePeriodMs, double filterAlpha)
{
    qDebug() << "[RpmCalculator] 初始化转速计算模块..."
             << "每转脉冲=" << pulsesPerRev
             << "采样周期=" << samplePeriodMs << "ms"
             << "滤波系数=" << filterAlpha;

    m_pulsesPerRev = pulsesPerRev;
    m_samplePeriodMs = samplePeriodMs;
    m_filterAlpha = qBound(0.01, filterAlpha, 1.0);  ///< 限制在有效范围

    reset();

    qDebug() << "[RpmCalculator] 初始化完成";
}

// ============================================================
// 数据处理
// ============================================================

void RpmCalculator::processPulseCount(int pulseCount, int direction)
{
    // 计算采样间隔
    qint64 elapsedMs = m_sampleTimer.restart();
    if (elapsedMs <= 0) {
        elapsedMs = m_samplePeriodMs;  ///< 使用默认值
    }

    // ---- 计算原始转速 ----
    int rawRpm = 0;

    if (pulseCount > 0) {
        // 频率测量法: RPM = (脉冲计数 / 每转脉冲数) * (60000 / 采样周期ms)
        // 公式: RPM = pulseCount * 60000 / (pulsesPerRev * samplePeriodMs)
        rawRpm = static_cast<int>(
            static_cast<double>(pulseCount) * 60000.0
            / (static_cast<double>(m_pulsesPerRev) * static_cast<double>(elapsedMs))
        );

        // 方向处理
        if (direction < 0) {
            rawRpm = -rawRpm;
        }

        // 限制在有效范围 (-120 ~ +120 rpm)
        rawRpm = qBound(-120, rawRpm, 120);

        // 计算原始频率
        m_result.rawFrequency = static_cast<double>(pulseCount) * 1000.0
                                 / static_cast<double>(elapsedMs);
    }

    m_result.rpm = rawRpm;
    m_result.direction = direction;
    m_result.valid = (pulseCount >= 0);

    // ---- 一阶低通滤波 ----
    int filteredRpm = applyLowPassFilter(rawRpm);
    m_result.filteredRpm = filteredRpm;

    // ---- 转速突变检测 ----
    m_result.suddenChange = false;
    if (!m_firstSample) {
        m_result.suddenChange = checkSuddenChange(filteredRpm);
    }

    // ---- 更新状态 ----
    m_lastRawRpm = rawRpm;
    m_lastFilteredRpm = filteredRpm;
    m_firstSample = false;

    // ---- 发送信号 ----
    emit rpmUpdated(filteredRpm, direction);

    if (m_result.suddenChange) {
        qDebug() << "[RpmCalculator] 转速突变! 旧:"
                 << m_lastFilteredRpm << "新:" << filteredRpm;
        emit suddenChangeDetected(m_lastFilteredRpm, filteredRpm);
    }
}

// ============================================================
// 参数设置
// ============================================================

void RpmCalculator::setPulsesPerRev(int ppr)
{
    if (ppr > 0) {
        m_pulsesPerRev = ppr;
    }
}

void RpmCalculator::setSamplePeriod(int ms)
{
    if (ms > 0) {
        m_samplePeriodMs = ms;
    }
}

void RpmCalculator::setFilterAlpha(double alpha)
{
    m_filterAlpha = qBound(0.01, alpha, 1.0);
}

void RpmCalculator::setSuddenChangeThreshold(int threshold)
{
    m_suddenChangeThreshold = qMax(0, threshold);
}

// ============================================================
// 重置
// ============================================================

void RpmCalculator::reset()
{
    m_result = RpmCalcResult();
    m_lastFilteredRpm = 0;
    m_lastRawRpm = 0;
    m_firstSample = true;
    m_sampleTimer.start();

    qDebug() << "[RpmCalculator] 计算器已重置";
}

// ============================================================
// 内部方法: 频率测量法
// ============================================================

int RpmCalculator::calculateByFrequency(int pulseCount)
{
    // 频率测量法: 适用于中高转速
    // RPM = pulseCount * 60000 / (pulsesPerRev * samplePeriodMs)
    if (m_pulsesPerRev <= 0 || m_samplePeriodMs <= 0) {
        return 0;
    }

    double rpm = static_cast<double>(pulseCount) * 60000.0
                 / (static_cast<double>(m_pulsesPerRev)
                    * static_cast<double>(m_samplePeriodMs));

    return static_cast<int>(std::round(rpm));
}

// ============================================================
// 内部方法: 周期测量法
// ============================================================

int RpmCalculator::calculateByPeriod(qint64 elapsedMs)
{
    // 周期测量法: 适用于低转速
    // RPM = 60000 / (elapsedMs * pulsesPerRev)
    if (m_pulsesPerRev <= 0 || elapsedMs <= 0) {
        return 0;
    }

    double rpm = 60000.0
                 / (static_cast<double>(elapsedMs)
                    * static_cast<double>(m_pulsesPerRev));

    return static_cast<int>(std::round(rpm));
}

// ============================================================
// 内部方法: 一阶低通滤波
// ============================================================

int RpmCalculator::applyLowPassFilter(int rawRpm)
{
    if (m_firstSample) {
        // 首次采样直接使用原始值
        return rawRpm;
    }

    // 一阶低通滤波: Y(n) = alpha * X(n) + (1 - alpha) * Y(n-1)
    double filtered = m_filterAlpha * rawRpm
                      + (1.0 - m_filterAlpha) * m_lastFilteredRpm;

    return static_cast<int>(std::round(filtered));
}

// ============================================================
// 内部方法: 转速突变检测
// ============================================================

bool RpmCalculator::checkSuddenChange(int newRpm)
{
    // 计算转速变化率 (rpm/s)
    // 假设采样周期为 m_samplePeriodMs
    double changeRate = qAbs(static_cast<double>(newRpm - m_lastFilteredRpm))
                        * 1000.0 / static_cast<double>(m_samplePeriodMs);

    return changeRate > m_suddenChangeThreshold;
}
