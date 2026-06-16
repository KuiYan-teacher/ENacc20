#ifndef ACC20_SENSOR_INTERFACE_H
#define ACC20_SENSOR_INTERFACE_H

#include <QObject>
#include <QTimer>

// ============================================================
// ACC20 主机接口DPU — 传感器接口
// 负责采集模拟量传感器信号和开关量输入
// 包括: 起动空气压力、扫气压力、冷却水温度、
//       滑油压力、排气温度、盘车机状态等
//
// 条件编译:
//   定义 ACC20_NO_HARDWARE 时使用模拟数据 (Windows开发用)
//   未定义时使用实际硬件 IO
// ============================================================

class SensorInterface : public QObject {
    Q_OBJECT

public:
    /// 构造函数
    /// @param parent Qt 父对象
    explicit SensorInterface(QObject *parent = nullptr);

    /// 初始化传感器接口
    bool initialize();

    /// 更新所有传感器读数 (周期调用)
    void update();

    // ===================== 模拟量传感器读数 =====================

    /// 起动空气压力 (bar, 0~40)
    float startAirPressure() const { return m_startAirPressure; }

    /// 扫气压力 (bar, 0~3)
    float scavengePressure() const { return m_scavengePressure; }

    /// 冷却水温度 (deg C, 0~100)
    float coolingWaterTemp() const { return m_coolingWaterTemp; }

    /// 滑油压力 (bar, 0~10)
    float lubeOilPressure() const { return m_lubeOilPressure; }

    /// 排气温度 (deg C, 0~600)
    float exhaustTemp() const { return m_exhaustTemp; }

    // ===================== 开关量输入 =====================

    /// 盘车机状态 (true=脱开/可起动, false=啮合/不可起动)
    bool turningGearDisengaged() const { return m_turningGearDisengaged; }

    /// 超速开关 (true=超速)
    bool overspeedSwitch() const { return m_overspeedSwitch; }

    /// 油雾探测器报警 (true=报警)
    bool oilMistDetector() const { return m_oilMistDetector; }

    /// 主机运转信号 (true=运转中)
    bool engineRunning() const { return m_engineRunning; }

    /// 实际转速 (rpm, 用于判定主机是否运转)
    int actualRpm() const { return m_actualRpm; }

    // ===================== 模拟输入 (供测试/仿真) =====================

    void setStartAirPressure(float bar);
    void setScavengePressure(float bar);
    void setCoolingWaterTemp(float temp);
    void setLubeOilPressure(float bar);
    void setExhaustTemp(float temp);
    void setTurningGearDisengaged(bool disengaged);
    void setOverspeedSwitch(bool active);
    void setOilMistDetector(bool active);
    void setEngineRunning(bool running);
    void setActualRpm(int rpm);

signals:
    /// 传感器数据更新信号
    void sensorDataUpdated();

    /// 模拟量报警信号
    /// @param sensorId  传感器标识
    /// @param value    当前值
    /// @param message  报警描述
    void analogAlarm(int sensorId, float value, const QString &message);

    /// 开关量状态变化信号
    /// @param inputId   输入标识
    /// @param active    当前状态
    void digitalInputChanged(int inputId, bool active);

private:
    /// 从硬件读取模拟量 (实际硬件 IO)
    void readAnalogInputs();

    /// 从硬件读取开关量 (实际硬件 IO)
    void readDigitalInputs();

    /// 更新模拟传感器数据 (仿真模式)
    void updateSimulatedData();

    // ---- 模拟量传感器 ----
    float m_startAirPressure;    ///< 起动空气压力 (bar)
    float m_scavengePressure;    ///< 扫气压力 (bar)
    float m_coolingWaterTemp;    ///< 冷却水温度 (deg C)
    float m_lubeOilPressure;     ///< 滑油压力 (bar)
    float m_exhaustTemp;         ///< 排气温度 (deg C)

    // ---- 开关量输入 ----
    bool m_turningGearDisengaged; ///< 盘车机脱开
    bool m_overspeedSwitch;      ///< 超速开关
    bool m_oilMistDetector;      ///< 油雾探测器
    bool m_engineRunning;        ///< 主机运转信号

    // ---- 转速 ----
    int  m_actualRpm;            ///< 实际转速 (rpm)

    // ---- 仿真计数器 ----
    int  m_simCounter;           ///< 仿真数据计数器
};

#endif // ACC20_SENSOR_INTERFACE_H
