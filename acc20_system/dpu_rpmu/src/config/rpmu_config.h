/*
 * @file rpmu_config.h
 * @brief 转速检测DPU配置管理
 *
 * 统一管理RPMU节点的所有可配置参数
 * 支持从INI文件加载和保存
 * 包含传感器参数、滤波参数、定时参数等
 */
#ifndef RPMU_CONFIG_H
#define RPMU_CONFIG_H

#include <QObject>
#include <QSettings>
#include <QString>

#include "can_protocol.h"

// ============================================================
// RPMU 配置管理类
// ============================================================

class RpmuConfig : public QObject {
    Q_OBJECT

public:
    /// 构造函数
    /// @param configPath 配置文件路径 (默认 "rpmu_config.ini")
    /// @param parent     Qt 父对象
    explicit RpmuConfig(const QString &configPath = "rpmu_config.ini",
                         QObject *parent = nullptr);

    // ===================== 节点标识 =====================
    DpuNodeId nodeId() const { return m_nodeId; }
    QString nodeName() const { return m_nodeName; }
    QString nodeType() const { return m_nodeType; }

    // ===================== CAN 通信 =====================
    QString can0Interface() const { return m_can0Interface; }
    QString can1Interface() const { return m_can1Interface; }
    int canBaudRate() const { return m_canBaudRate; }

    // ===================== 传感器参数 =====================
    int pulsesPerRev() const { return m_pulsesPerRev; }
    int samplePeriod() const { return m_samplePeriod; }
    bool directionDetect() const { return m_directionDetect; }
    int suddenChangeThreshold() const { return m_suddenChangeThreshold; }

    // ===================== 滤波参数 =====================
    double filterAlpha() const { return m_filterAlpha; }

    // ===================== 定时参数 =====================
    int heartbeatInterval() const { return m_heartbeatInterval; }
    int rpmDataInterval() const { return m_rpmDataInterval; }
    int statusInterval() const { return m_statusInterval; }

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

    // ---- 传感器参数 ----
    int  m_pulsesPerRev;           ///< 每转脉冲数 (默认60)
    int  m_samplePeriod;           ///< 采样周期 (ms, 默认100)
    bool m_directionDetect;        ///< 方向检测使能 (默认true)
    int  m_suddenChangeThreshold;  ///< 转速突变阈值 (rpm/s, 默认50)

    // ---- 滤波参数 ----
    double m_filterAlpha;  ///< 一阶低通滤波器系数 (默认0.3)

    // ---- 定时参数 ----
    int m_heartbeatInterval;  ///< 心跳发送间隔 (ms, 默认100)
    int m_rpmDataInterval;    ///< 转速数据发送周期 (ms, 默认100)
    int m_statusInterval;     ///< 状态数据发送周期 (ms, 默认500)
};

#endif // RPMU_CONFIG_H
