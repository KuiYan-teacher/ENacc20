#ifndef ACC20_DGU_CONFIG_H
#define ACC20_DGU_CONFIG_H

#include <QObject>
#include <QSettings>
#include <QString>

#include "can_protocol.h"

// ============================================================
// ACC20 数字调速器DPU (DGU) 配置管理
// 基于 QSettings 的 INI 格式配置文件
// 管理 DGU 节点的所有可配置参数
// ============================================================

class DguConfig : public QObject {
    Q_OBJECT

public:
    /// 构造函数
    /// @param configPath 配置文件路径 (默认 "dgu_config.ini")
    /// @param parent     Qt 父对象
    explicit DguConfig(const QString &configPath = "dgu_config.ini",
                       QObject *parent = nullptr);

    // ===================== 节点标识 =====================
    DpuNodeId nodeId() const { return m_nodeId; }
    QString nodeName() const { return m_nodeName; }
    QString nodeType() const { return m_nodeType; }

    // ===================== CAN 通信 =====================
    QString can0Interface() const { return m_can0Interface; }
    QString can1Interface() const { return m_can1Interface; }
    int canBaudRate() const { return m_canBaudRate; }

    // ===================== PID 参数 =====================
    double pidKp() const { return m_pidKp; }
    double pidKi() const { return m_pidKi; }
    double pidKd() const { return m_pidKd; }
    double pidOutputMin() const { return m_pidOutputMin; }
    double pidOutputMax() const { return m_pidOutputMax; }
    double pidSampleTimeMs() const { return m_pidSampleTimeMs; }
    double pidIntegralLimit() const { return m_pidIntegralLimit; }

    // ===================== 转速限制 =====================
    int minStableRpm() const { return m_minStableRpm; }
    int maxRpm() const { return m_maxRpm; }
    int criticalRpmLow() const { return m_criticalRpmLow; }
    int criticalRpmHigh() const { return m_criticalRpmHigh; }
    int slowDownLimit() const { return m_slowDownLimit; }
    int chiefEngineerLimit() const { return m_chiefEngineerLimit; }
    int manualLimit() const { return m_manualLimit; }

    // ===================== 定时参数 =====================
    int dataRefreshMs() const { return m_dataRefreshMs; }
    int heartbeatMs() const { return m_heartbeatMs; }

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

    // ---- PID 参数 ----
    double m_pidKp;
    double m_pidKi;
    double m_pidKd;
    double m_pidOutputMin;
    double m_pidOutputMax;
    double m_pidSampleTimeMs;
    double m_pidIntegralLimit;

    // ---- 转速限制 ----
    int m_minStableRpm;
    int m_maxRpm;
    int m_criticalRpmLow;
    int m_criticalRpmHigh;
    int m_slowDownLimit;
    int m_chiefEngineerLimit;
    int m_manualLimit;

    // ---- 定时参数 ----
    int m_dataRefreshMs;
    int m_heartbeatMs;
};

#endif // ACC20_DGU_CONFIG_H
