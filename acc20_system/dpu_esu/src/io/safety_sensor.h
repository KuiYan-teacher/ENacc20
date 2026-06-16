/*
 * @file safety_sensor.h
 * @brief 安全传感器数据采集接口
 *
 * 负责采集安全单元所需的各种传感器数据
 * 包括模拟量传感器 (滑油压力、冷却水温度等) 和开关量 (超速开关)
 *
 * 条件编译:
 *   定义 ACC20_NO_HARDWARE 时使用模拟数据 (Windows开发用)
 *   未定义时从实际硬件接口读取
 */
#ifndef SAFETY_SENSOR_H
#define SAFETY_SENSOR_H

#include <QObject>
#include <QTimer>
#include <QElapsedTimer>

// ============================================================
// 安全传感器数据结构
// ============================================================

/// 安全传感器采集数据
struct SafetySensorData {
    // ---- 模拟量传感器 ----
    double lubeOilPressure;        ///< 滑油压力 (bar), 正常范围 2.0~6.0
    double coolingWaterTemp;       ///< 冷却水温度 (deg C), 正常范围 60~90
    double exhaustTemp;           ///< 排气温度 (deg C), 正常范围 200~400
    double oilMistDensity;         ///< 油雾浓度 (mg/L), 正常范围 0~0.3
    double thrustBearingTemp;      ///< 推力轴承温度 (deg C), 正常范围 40~75

    // ---- 开关量传感器 ----
    bool   overspeedSwitch;        ///< 超速开关 (true=超速)

    // ---- 传感器状态 ----
    bool   sensorValid;            ///< 传感器数据是否有效

    /// 默认构造 (正常值)
    SafetySensorData()
        : lubeOilPressure(4.0)
        , coolingWaterTemp(70.0)
        , exhaustTemp(300.0)
        , oilMistDensity(0.1)
        , thrustBearingTemp(55.0)
        , overspeedSwitch(false)
        , sensorValid(true)
    {}
};

// ============================================================
// 安全传感器接口类
// ============================================================

class SafetySensor : public QObject {
    Q_OBJECT

public:
    /// 构造函数
    /// @param parent Qt 父对象
    explicit SafetySensor(QObject *parent = nullptr);

    /// 析构函数
    ~SafetySensor();

    /// 初始化传感器接口
    /// @return true=初始化成功
    bool initialize();

    /// 获取最新传感器数据
    SafetySensorData currentData() const { return m_currentData; }

    /// 更新传感器数据 (供外部调用或定时器触发)
    void updateSensorData();

    /// 设置模拟数据 (用于测试/开发模式)
    void setSimulatedData(const SafetySensorData &data);

    /// 传感器是否正常
    bool isSensorValid() const { return m_currentData.sensorValid; }

signals:
    /// 传感器数据更新信号
    void dataUpdated(const SafetySensorData &data);

    /// 传感器故障信号
    void sensorFault(const QString &description);

private:
    /// 从硬件读取传感器数据
    void readFromHardware();

    /// 生成模拟传感器数据 (开发模式)
    void generateSimulatedData();

    // ---- 成员变量 ----
    SafetySensorData m_currentData;  ///< 当前传感器数据
    QTimer *m_sampleTimer;            ///< 采样定时器
    QElapsedTimer m_updateTimer;      ///< 更新时间戳

    // ---- 模拟数据参数 (开发模式) ----
    double m_simLubeOilBase;         ///< 模拟滑油压力基准值
    double m_simCoolingWaterBase;     ///< 模拟冷却水温度基准值
    double m_simExhaustBase;          ///< 模拟排气温度基准值
    double m_simOilMistBase;          ///< 模拟油雾浓度基准值
    double m_simThrustBearingBase;    ///< 模拟推力轴承温度基准值
    int    m_simUpdateCount;          ///< 模拟更新计数
};

#endif // SAFETY_SENSOR_H
