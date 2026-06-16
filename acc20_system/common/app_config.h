#ifndef ACC20_APP_CONFIG_H
#define ACC20_APP_CONFIG_H

#include <QObject>
#include <QSettings>
#include <QString>

#include "can_protocol.h"

// ============================================================
// ACC20 应用配置管理
// 基于 QSettings 的 INI 格式配置文件管理
// 统一管理所有 DPU 节点的可配置参数
// ============================================================

class AppConfig : public QObject {
    Q_OBJECT

public:
    /// 构造函数
    /// @param configPath 配置文件路径 (默认 "acc20.ini")
    /// @param parent     Qt 父对象
    explicit AppConfig(const QString &configPath = "acc20.ini",
                       QObject *parent = nullptr);

    // ===================== 节点标识 =====================
    DpuNodeId nodeId() const { return m_nodeId; }
    QString nodeName() const { return m_nodeName; }
    QString nodeType() const { return m_nodeType; }

    void setNodeId(DpuNodeId id) { m_nodeId = id; }
    void setNodeName(const QString &name) { m_nodeName = name; }
    void setNodeType(const QString &type) { m_nodeType = type; }

    // ===================== CAN 通信 =====================
    QString can0Interface() const { return m_can0Interface; }
    QString can1Interface() const { return m_can1Interface; }
    int canBaudRate() const { return m_canBaudRate; }

    void setCan0Interface(const QString &iface) { m_can0Interface = iface; }
    void setCan1Interface(const QString &iface) { m_can1Interface = iface; }
    void setCanBaudRate(int rate) { m_canBaudRate = rate; }

    // ===================== 心跳参数 =====================
    int heartbeatIntervalMs() const { return m_heartbeatIntervalMs; }
    int heartbeatTimeoutMs() const { return m_heartbeatTimeoutMs; }

    void setHeartbeatIntervalMs(int ms) { m_heartbeatIntervalMs = ms; }
    void setHeartbeatTimeoutMs(int ms) { m_heartbeatTimeoutMs = ms; }

    // ===================== 转速限制 =====================
    int minStableRpm() const { return m_minStableRpm; }
    int maxRpm() const { return m_maxRpm; }
    int criticalRpmLow() const { return m_criticalRpmLow; }
    int criticalRpmHigh() const { return m_criticalRpmHigh; }

    void setMinStableRpm(int rpm) { m_minStableRpm = rpm; }
    void setMaxRpm(int rpm) { m_maxRpm = rpm; }
    void setCriticalRpmLow(int rpm) { m_criticalRpmLow = rpm; }
    void setCriticalRpmHigh(int rpm) { m_criticalRpmHigh = rpm; }

    // ===================== 报警阈值 =====================
    int lubeOilPressureLow() const { return m_lubeOilPressureLow; }
    int coolingWaterTempHigh() const { return m_coolingWaterTempHigh; }
    int overspeedLimit() const { return m_overspeedLimit; }
    int startAirPressureMin() const { return m_startAirPressureMin; }

    void setLubeOilPressureLow(int val) { m_lubeOilPressureLow = val; }
    void setCoolingWaterTempHigh(int val) { m_coolingWaterTempHigh = val; }
    void setOverspeedLimit(int val) { m_overspeedLimit = val; }
    void setStartAirPressureMin(int val) { m_startAirPressureMin = val; }

    // ===================== PID 参数 (DGU 用) =====================
    double pidKp() const { return m_pidKp; }
    double pidKi() const { return m_pidKi; }
    double pidKd() const { return m_pidKd; }

    void setPidKp(double val) { m_pidKp = val; }
    void setPidKi(double val) { m_pidKi = val; }
    void setPidKd(double val) { m_pidKd = val; }

    // ===================== 数据刷新周期 =====================
    int dataRefreshIntervalMs() const { return m_dataRefreshIntervalMs; }

    void setDataRefreshIntervalMs(int ms) { m_dataRefreshIntervalMs = ms; }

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

    // ---- 心跳参数 ----
    int m_heartbeatIntervalMs;
    int m_heartbeatTimeoutMs;

    // ---- 转速限制 ----
    int m_minStableRpm;
    int m_maxRpm;
    int m_criticalRpmLow;
    int m_criticalRpmHigh;

    // ---- 报警阈值 ----
    int m_lubeOilPressureLow;
    int m_coolingWaterTempHigh;
    int m_overspeedLimit;
    int m_startAirPressureMin;

    // ---- PID 参数 ----
    double m_pidKp;
    double m_pidKi;
    double m_pidKd;

    // ---- 数据刷新周期 ----
    int m_dataRefreshIntervalMs;
};

#endif // ACC20_APP_CONFIG_H
