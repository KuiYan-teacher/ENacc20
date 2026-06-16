/*
 * @file esu_config.h
 * @brief 主机安全单元配置管理
 *
 * 统一管理ESU节点的所有可配置参数
 * 支持从INI文件加载和保存
 * 包含安全参数阈值、延时、报警取消窗口等
 */
#ifndef ESU_CONFIG_H
#define ESU_CONFIG_H

#include <QObject>
#include <QSettings>
#include <QString>

#include "can_protocol.h"

// ============================================================
// 安全参数配置项
// ============================================================

/// 安全参数ID枚举
enum SafetyParamId : uint16_t {
    SAFETY_LOBE_OIL_PRESSURE_LOW = 0x0101,  ///< 滑油压力低
    SAFETY_COOLING_WATER_TEMP_HIGH = 0x0102, ///< 冷却水温度高
    SAFETY_OVERSPEED              = 0x0103, ///< 超速
    SAFETY_EXHAUST_TEMP_HIGH      = 0x0104, ///< 排气温度高
    SAFETY_OIL_MIST_DENSITY_HIGH  = 0x0105, ///< 油雾浓度高
    SAFETY_THRUST_BEARING_TEMP    = 0x0106  ///< 推力轴承温度高
};

/// 安全参数配置结构体
struct SafetyParamConfig {
    SafetyParamId id;       ///< 参数ID
    QString name;           ///< 参数名称 (中文)
    AlarmType alarmType;    ///< 报警等级 (SLOW_DOWN / SHUT_DOWN)
    double threshold;       ///< 触发阈值
    int delayMs;            ///< 延时确认 (毫秒)
    bool cancellable;       ///< 是否可取消
};

// ============================================================
// ESU 配置管理类
// ============================================================

class EsuConfig : public QObject {
    Q_OBJECT

public:
    /// 构造函数
    /// @param configPath 配置文件路径 (默认 "esu_config.ini")
    /// @param parent     Qt 父对象
    explicit EsuConfig(const QString &configPath = "esu_config.ini",
                        QObject *parent = nullptr);

    // ===================== 节点标识 =====================
    DpuNodeId nodeId() const { return m_nodeId; }
    QString nodeName() const { return m_nodeName; }
    QString nodeType() const { return m_nodeType; }

    // ===================== CAN 通信 =====================
    QString can0Interface() const { return m_can0Interface; }
    QString can1Interface() const { return m_can1Interface; }
    int canBaudRate() const { return m_canBaudRate; }

    // ===================== 安全参数阈值 =====================
    double lubeOilPressureLow() const { return m_lubeOilPressureLow; }
    int lubeOilPressureLowDelay() const { return m_lubeOilPressureLowDelay; }

    double coolingWaterTempHigh() const { return m_coolingWaterTempHigh; }
    int coolingWaterTempHighDelay() const { return m_coolingWaterTempHighDelay; }

    int overspeedLimit() const { return m_overspeedLimit; }
    int overspeedDelay() const { return m_overspeedDelay; }

    double exhaustTempHigh() const { return m_exhaustTempHigh; }
    int exhaustTempHighDelay() const { return m_exhaustTempHighDelay; }

    double oilMistDensityHigh() const { return m_oilMistDensityHigh; }
    int oilMistDensityHighDelay() const { return m_oilMistDensityHighDelay; }

    double thrustBearingTempHigh() const { return m_thrustBearingTempHigh; }
    int thrustBearingTempHighDelay() const { return m_thrustBearingTempHighDelay; }

    // ===================== 报警参数 =====================
    int slowDownCancelWindow() const { return m_slowDownCancelWindow; }
    int shutDownCancelWindow() const { return m_shutDownCancelWindow; }

    // ===================== 定时参数 =====================
    int safetyCheckInterval() const { return m_safetyCheckInterval; }
    int heartbeatInterval() const { return m_heartbeatInterval; }
    int dataRefreshInterval() const { return m_dataRefreshInterval; }

    // ===================== 安全参数列表 =====================

    /// 获取所有安全参数配置
    QList<SafetyParamConfig> safetyParams() const { return m_safetyParams; }

    // ===================== 操作 =====================

    /// 从配置文件加载参数
    bool load();

    /// 保存参数到配置文件
    bool save();

    /// 恢复默认值
    void setDefaults();

signals:
    /// 配置变更信号
    void configChanged();

private:
    /// 构建安全参数列表
    void buildSafetyParams();

    QSettings *m_settings;

    // ---- 节点标识 ----
    DpuNodeId m_nodeId;
    QString   m_nodeName;
    QString   m_nodeType;

    // ---- CAN 通信 ----
    QString m_can0Interface;
    QString m_can1Interface;
    int     m_canBaudRate;

    // ---- 安全参数阈值 ----
    double m_lubeOilPressureLow;      ///< 滑油压力低阈值 (bar)
    int    m_lubeOilPressureLowDelay; ///< 滑油压力低延时 (秒)

    double m_coolingWaterTempHigh;      ///< 冷却水温度高阈值 (deg C)
    int    m_coolingWaterTempHighDelay; ///< 冷却水温度高延时 (秒)

    int m_overspeedLimit;   ///< 超速阈值 (rpm)
    int m_overspeedDelay;   ///< 超速延时 (秒)

    double m_exhaustTempHigh;      ///< 排气温度高阈值 (deg C)
    int    m_exhaustTempHighDelay; ///< 排气温度高延时 (秒)

    double m_oilMistDensityHigh;      ///< 油雾浓度高阈值 (mg/L)
    int    m_oilMistDensityHighDelay; ///< 油雾浓度高延时 (秒)

    double m_thrustBearingTempHigh;      ///< 推力轴承温度高阈值 (deg C)
    int    m_thrustBearingTempHighDelay; ///< 推力轴承温度高延时 (秒)

    // ---- 报警参数 ----
    int m_slowDownCancelWindow;  ///< 降速取消窗口 (秒)
    int m_shutDownCancelWindow;  ///< 停车取消窗口 (秒)

    // ---- 定时参数 ----
    int m_safetyCheckInterval;   ///< 安全参数检查周期 (ms)
    int m_heartbeatInterval;     ///< 心跳发送间隔 (ms)
    int m_dataRefreshInterval;   ///< 数据刷新周期 (ms)

    // ---- 安全参数列表 ----
    QList<SafetyParamConfig> m_safetyParams;
};

#endif // ESU_CONFIG_H
