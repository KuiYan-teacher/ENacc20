/*
 * @file rpm_sensor.h
 * @brief 转速传感器接口
 *
 * 负责采集主机转速脉冲信号
 * 支持磁电式和光电式转速传感器
 * 提供脉冲计数和方向检测功能
 *
 * 条件编译:
 *   定义 ACC20_NO_HARDWARE 时使用模拟数据 (Windows开发用)
 *   未定义时从实际硬件接口读取
 */
#ifndef RPM_SENSOR_H
#define RPM_SENSOR_H

#include <QObject>
#include <QTimer>
#include <QElapsedTimer>

// ============================================================
// 转速传感器数据结构
// ============================================================

/// 转速传感器采集数据
struct RpmSensorData {
    int    pulseCount;       ///< 本采样周期脉冲计数
    int    direction;        ///< 旋转方向: 1=正车, 0=停车, -1=倒车
    bool   sensorAValid;     ///< 传感器A信号有效
    bool   sensorBValid;     ///< 传感器B信号有效 (用于方向检测)
    qint64 timestamp;        ///< 采样时间戳 (ms)

    /// 默认构造
    RpmSensorData()
        : pulseCount(0)
        , direction(0)
        , sensorAValid(true)
        , sensorBValid(true)
        , timestamp(0)
    {}
};

// ============================================================
// 转速传感器接口类
// ============================================================

class RpmSensor : public QObject {
    Q_OBJECT

public:
    /// 构造函数
    /// @param parent Qt 父对象
    explicit RpmSensor(QObject *parent = nullptr);

    /// 析构函数
    ~RpmSensor();

    /// 初始化传感器接口
    /// @param pulsesPerRev 每转脉冲数
    /// @param directionDetect 是否启用方向检测
    /// @return true=初始化成功
    bool initialize(int pulsesPerRev, bool directionDetect);

    /// 获取最新传感器数据
    RpmSensorData currentData() const { return m_currentData; }

    /// 获取本采样周期脉冲计数
    int pulseCount() const { return m_currentData.pulseCount; }

    /// 获取旋转方向
    int direction() const { return m_currentData.direction; }

    /// 更新传感器数据 (供定时器触发)
    void updateSensorData();

    /// 设置模拟数据 (用于测试/开发模式)
    void setSimulatedRpm(int rpm);

    /// 设置模拟脉冲计数 (用于测试)
    void setSimulatedPulseCount(int count, int dir = 0);

    /// 传感器是否正常
    bool isSensorValid() const {
        return m_currentData.sensorAValid;
    }

    /// 重置脉冲计数器
    void resetPulseCounter();

signals:
    /// 脉冲计数更新信号
    void pulseCountUpdated(int count, int direction);

    /// 传感器故障信号
    void sensorFault(const QString &description);

    /// 转速突变报警信号
    void suddenChangeDetected(int oldRpm, int newRpm);

private:
    /// 从硬件读取脉冲计数
    void readFromHardware();

    /// 生成模拟脉冲数据 (开发模式)
    void generateSimulatedData();

    // ---- 成员变量 ----
    RpmSensorData m_currentData;  ///< 当前传感器数据
    QTimer *m_sampleTimer;        ///< 采样定时器
    QElapsedTimer m_sampleTimerAcc; ///< 精确采样计时器

    // ---- 配置参数 ----
    int  m_pulsesPerRev;           ///< 每转脉冲数
    bool m_directionDetect;        ///< 方向检测使能

    // ---- 模拟数据参数 (开发模式) ----
    int m_simRpm;                  ///< 模拟转速 (rpm)
    int m_simUpdateCount;          ///< 模拟更新计数
    int m_lastPulseCount;          ///< 上次脉冲计数 (用于突变检测)
};

#endif // RPM_SENSOR_H
