#ifndef ACC20_MEI_CONFIG_H
#define ACC20_MEI_CONFIG_H

#include <QObject>
#include <QSettings>
#include <QString>

#include "can_protocol.h"

// ============================================================
// ACC20 主机接口DPU (MEI) 配置管理
// 基于 QSettings 的 INI 格式配置文件
// 管理 MEI 节点的所有可配置参数
// ============================================================

class MeiConfig : public QObject {
    Q_OBJECT

public:
    /// 构造函数
    /// @param configPath 配置文件路径 (默认 "mei_config.ini")
    /// @param parent     Qt 父对象
    explicit MeiConfig(const QString &configPath = "mei_config.ini",
                       QObject *parent = nullptr);

    // ===================== 节点标识 =====================
    DpuNodeId nodeId() const { return m_nodeId; }
    QString nodeName() const { return m_nodeName; }
    QString nodeType() const { return m_nodeType; }

    // ===================== CAN 通信 =====================
    QString can0Interface() const { return m_can0Interface; }
    QString can1Interface() const { return m_can1Interface; }
    int canBaudRate() const { return m_canBaudRate; }

    // ===================== 主机控制参数 =====================
    int startTimeout() const { return m_startTimeout; }           ///< 起动超时 (秒)
    int maxStartAttempts() const { return m_maxStartAttempts; }   ///< 最大连续起动次数
    int startAirPressureThreshold() const { return m_startAirPressureThreshold; } ///< 起动空气压力阈值 (bar)
    int reversingTimeout() const { return m_reversingTimeout; }     ///< 换向超时 (秒)
    int runningRpmThreshold() const { return m_runningRpmThreshold; } ///< 判定运转转速阈值 (rpm)

    // ===================== 报警阈值 =====================
    int lubeOilPressureLow() const { return m_lubeOilPressureLow; }       ///< 滑油低压报警 (bar)
    int coolingWaterTempHigh() const { return m_coolingWaterTempHigh; }   ///< 缸套水高温报警 (deg C)
    int startAirPressureMin() const { return m_startAirPressureMin; }     ///< 起动空气最低压力 (bar)

    // ===================== 定时参数 =====================
    int dataRefreshMs() const { return m_dataRefreshMs; }   ///< 数据刷新周期 (ms)
    int heartbeatMs() const { return m_heartbeatMs; }       ///< 心跳间隔 (ms)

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
    QSettings *m_settings;

    // ---- 节点标识 ----
    DpuNodeId m_nodeId;
    QString   m_nodeName;
    QString   m_nodeType;

    // ---- CAN 通信 ----
    QString m_can0Interface;
    QString m_can1Interface;
    int     m_canBaudRate;

    // ---- 主机控制参数 ----
    int m_startTimeout;               ///< 起动超时 (秒)
    int m_maxStartAttempts;           ///< 最大连续起动次数
    int m_startAirPressureThreshold; ///< 起动空气压力阈值 (bar)
    int m_reversingTimeout;           ///< 换向超时 (秒)
    int m_runningRpmThreshold;       ///< 判定运转转速阈值 (rpm)

    // ---- 报警阈值 ----
    int m_lubeOilPressureLow;        ///< 滑油低压报警 (bar)
    int m_coolingWaterTempHigh;      ///< 缸套水高温报警 (deg C)
    int m_startAirPressureMin;       ///< 起动空气最低压力 (bar)

    // ---- 定时参数 ----
    int m_dataRefreshMs;             ///< 数据刷新周期 (ms)
    int m_heartbeatMs;               ///< 心跳间隔 (ms)
};

#endif // ACC20_MEI_CONFIG_H
