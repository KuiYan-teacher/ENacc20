/*
 * @file ltu_config.h
 * @brief 车钟DPU配置管理
 *
 * 统一管理车钟DPU的所有可配置参数
 * 支持从INI文件加载和保存
 *
 * 对标 Kongsberg ACC20 系统LTU配置
 */
#ifndef LTU_CONFIG_H
#define LTU_CONFIG_H

#include <QObject>
#include <QSettings>
#include <QString>

/// 车钟DPU配置管理
/// 统一管理所有可配置参数，支持从文件加载和保存
class LtuConfig : public QObject {
    Q_OBJECT

public:
    /// 构造函数
    /// @param configPath 配置文件路径 (默认 "ltu_config.ini")
    /// @param parent     Qt父对象
    explicit LtuConfig(const QString &configPath = "ltu_config.ini",
                      QObject *parent = nullptr);

    // ===================== 节点标识 =====================
    int nodeId() const { return m_nodeId; }
    QString nodeName() const { return m_nodeName; }
    QString nodeType() const { return m_nodeType; }

    // ===================== CAN通信 =====================
    QString can0Interface() const { return m_can0Interface; }
    QString can1Interface() const { return m_can1Interface; }
    int canBaudRate() const { return m_canBaudRate; }

    // ===================== 编码器参数 =====================
    /// 编码器类型: "analog" 或 "digital"
    QString encoderType() const { return m_encoderType; }
    /// 最小电压 (V)
    double voltageMin() const { return m_voltageMin; }
    /// 最大电压 (V)
    double voltageMax() const { return m_voltageMax; }
    /// 输入模式: "voltage" 或 "current"
    QString inputMode() const { return m_inputMode; }
    /// 滞回阈值 (rpm)
    int hysteresis() const { return m_hysteresis; }

    // ===================== 定时参数 =====================
    /// 车钟数据发送周期 (ms)
    int telegraphIntervalMs() const { return m_telegraphIntervalMs; }
    /// 手柄采样周期 (ms)
    int sampleIntervalMs() const { return m_sampleIntervalMs; }
    /// 心跳发送间隔 (ms)
    int heartbeatIntervalMs() const { return m_heartbeatIntervalMs; }

    // ===================== 按钮配置 =====================
    bool hasBridgeButton() const { return m_hasBridgeButton; }
    bool hasEcrButton() const { return m_hasEcrButton; }
    bool hasLocalButton() const { return m_hasLocalButton; }
    bool hasAuxButtons() const { return m_hasAuxButtons; }
    bool hasEmergencyStop() const { return m_hasEmergencyStop; }
    bool hasWrongWayIndicator() const { return m_hasWrongWayIndicator; }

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
    int     m_nodeId;
    QString m_nodeName;
    QString m_nodeType;

    // ---- CAN通信 ----
    QString m_can0Interface;
    QString m_can1Interface;
    int     m_canBaudRate;

    // ---- 编码器参数 ----
    QString m_encoderType;
    double  m_voltageMin;
    double  m_voltageMax;
    QString m_inputMode;
    int     m_hysteresis;

    // ---- 定时参数 ----
    int m_telegraphIntervalMs;
    int m_sampleIntervalMs;
    int m_heartbeatIntervalMs;

    // ---- 按钮配置 ----
    bool m_hasBridgeButton;
    bool m_hasEcrButton;
    bool m_hasLocalButton;
    bool m_hasAuxButtons;
    bool m_hasEmergencyStop;
    bool m_hasWrongWayIndicator;
};

#endif // LTU_CONFIG_H
