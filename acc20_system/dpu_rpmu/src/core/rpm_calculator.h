/*
 * @file rpm_calculator.h
 * @brief 转速计算模块
 *
 * 实现主机转速的计算和滤波
 * 包括:
 *   - 转速计算: 基于脉冲计数和定时测量 (频率测量法 / 周期测量法)
 *   - 滤波: 一阶低通滤波器, 消除噪声
 *   - 方向检测: 基于双传感器相位差
 *   - 异常检测: 转速突变报警
 *
 * 对标 Kongsberg ACC20 系统的 RPM Detector Unit 转速计算
 */
#ifndef RPM_CALCULATOR_H
#define RPM_CALCULATOR_H

#include <QObject>
#include <QElapsedTimer>

// ============================================================
// 转速计算结果
// ============================================================

/// 转速计算结果
struct RpmCalcResult {
    int    rpm;              ///< 计算得到的转速 (rpm, -120~+120)
    int    filteredRpm;      ///< 滤波后的转速 (rpm)
    int    direction;        ///< 旋转方向: 1=正车, 0=停车, -1=倒车
    bool   valid;            ///< 数据是否有效
    bool   suddenChange;    ///< 是否检测到转速突变
    double rawFrequency;     ///< 原始频率 (Hz)

    /// 默认构造
    RpmCalcResult()
        : rpm(0)
        , filteredRpm(0)
        , direction(0)
        , valid(false)
        , suddenChange(false)
        , rawFrequency(0.0)
    {}
};

// ============================================================
// 转速计算类
// ============================================================

class RpmCalculator : public QObject {
    Q_OBJECT

public:
    /// 构造函数
    /// @param parent Qt 父对象
    explicit RpmCalculator(QObject *parent = nullptr);

    /// 析构函数
    ~RpmCalculator();

    // ===================== 初始化 =====================

    /// 初始化计算参数
    /// @param pulsesPerRev 每转脉冲数
    /// @param samplePeriodMs 采样周期 (毫秒)
    /// @param filterAlpha 一阶低通滤波器系数 (0.0~1.0)
    void initialize(int pulsesPerRev, int samplePeriodMs, double filterAlpha);

    // ===================== 数据处理 =====================

    /// 输入脉冲计数, 计算转速
    /// @param pulseCount 脉冲计数
    /// @param direction 旋转方向 (1=正车, 0=停车, -1=倒车)
    void processPulseCount(int pulseCount, int direction);

    /// 获取最新计算结果
    RpmCalcResult result() const { return m_result; }

    /// 获取滤波后转速
    int filteredRpm() const { return m_result.filteredRpm; }

    /// 获取原始转速
    int rawRpm() const { return m_result.rpm; }

    /// 获取旋转方向
    int direction() const { return m_result.direction; }

    /// 数据是否有效
    bool isValid() const { return m_result.valid; }

    // ===================== 参数设置 =====================

    /// 设置每转脉冲数
    void setPulsesPerRev(int ppr);

    /// 设置采样周期
    void setSamplePeriod(int ms);

    /// 设置滤波器系数
    void setFilterAlpha(double alpha);

    /// 设置转速突变阈值 (rpm/s)
    void setSuddenChangeThreshold(int threshold);

    // ===================== 重置 =====================

    /// 重置计算器状态
    void reset();

signals:
    /// 转速更新信号
    /// @param rpm 滤波后转速
    /// @param direction 旋转方向
    void rpmUpdated(int rpm, int direction);

    /// 转速突变报警信号
    /// @param oldRpm 旧转速
    /// @param newRpm 新转速
    void suddenChangeDetected(int oldRpm, int newRpm);

    /// 数据有效性变化信号
    void validityChanged(bool valid);

private:
    // ===================== 内部方法 =====================

    /// 频率测量法计算转速 (适用于中高转速)
    int calculateByFrequency(int pulseCount);

    /// 周期测量法计算转速 (适用于低转速)
    int calculateByPeriod(qint64 elapsedMs);

    /// 一阶低通滤波
    int applyLowPassFilter(int rawRpm);

    /// 检测转速突变
    bool checkSuddenChange(int newRpm);

    // ===================== 成员变量 ----

    // ---- 配置参数 ----
    int    m_pulsesPerRev;          ///< 每转脉冲数
    int    m_samplePeriodMs;        ///< 采样周期 (ms)
    double m_filterAlpha;           ///< 一阶低通滤波器系数
    int    m_suddenChangeThreshold; ///< 转速突变阈值 (rpm/s)

    // ---- 计算状态 ----
    RpmCalcResult m_result;         ///< 最新计算结果
    int    m_lastFilteredRpm;       ///< 上次滤波后转速
    int    m_lastRawRpm;            ///< 上次原始转速
    bool   m_firstSample;           ///< 是否为首次采样

    // ---- 采样计时 ----
    QElapsedTimer m_sampleTimer;    ///< 采样间隔计时器
};

#endif // RPM_CALCULATOR_H
