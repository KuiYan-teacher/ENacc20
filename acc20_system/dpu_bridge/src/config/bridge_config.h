/*
 * @file bridge_config.h
 * @brief 驾驶台配置管理
 *
 * 统一管理驾驶台DPU的所有可配置参数
 * 支持从INI文件加载和保存
 */
#ifndef BRIDGE_CONFIG_H
#define BRIDGE_CONFIG_H

#include <QObject>
#include <QSettings>
#include <QString>

/// 驾驶台配置管理
/// 统一管理所有可配置参数，支持从文件加载和保存
class BridgeConfig : public QObject {
    Q_OBJECT

public:
    explicit BridgeConfig(const QString &configPath = "bridge_config.ini",
                          QObject *parent = nullptr);

    // ===================== 节点标识 =====================
    int nodeId() const { return m_nodeId; }
    QString nodeName() const { return m_nodeName; }
    QString nodeType() const { return m_nodeType; }

    // ===================== CAN通信 =====================
    QString can0Interface() const { return m_can0Interface; }
    QString can1Interface() const { return m_can1Interface; }
    int canBaudRate() const { return m_canBaudRate; }

    // ===================== Modbus通信 =====================
    QString modbusPort() const { return m_modbusPort; }
    int modbusBaudRate() const { return m_modbusBaudRate; }

    // ===================== 转速限制 =====================
    int minStableRpm() const { return m_minStableRpm; }
    int maxRpm() const { return m_maxRpm; }
    int criticalRpmLow() const { return m_criticalRpmLow; }
    int criticalRpmHigh() const { return m_criticalRpmHigh; }

    // ===================== 报警阈值 =====================
    int lubeOilPressureLow() const { return m_lubeOilPressureLow; }
    int coolingWaterTempHigh() const { return m_coolingWaterTempHigh; }
    int overspeedLimit() const { return m_overspeedLimit; }

    // ===================== PID参数 =====================
    double pidKp() const { return m_pidKp; }
    double pidKi() const { return m_pidKi; }
    double pidKd() const { return m_pidKd; }

    // ===================== 操作 =====================
    bool load();
    bool save();
    void setDefaults();

    // 修改器
    void setNodeId(int id) { m_nodeId = id; }
    void setNodeName(const QString &name) { m_nodeName = name; }
    void setNodeType(const QString &type) { m_nodeType = type; }

signals:
    void configChanged();

private:
    QSettings *m_settings;

    // 节点标识
    int m_nodeId;
    QString m_nodeName;
    QString m_nodeType;

    // CAN通信
    QString m_can0Interface;
    QString m_can1Interface;
    int m_canBaudRate;

    // Modbus通信
    QString m_modbusPort;
    int m_modbusBaudRate;

    // 转速限制
    int m_minStableRpm;
    int m_maxRpm;
    int m_criticalRpmLow;
    int m_criticalRpmHigh;

    // 报警阈值
    int m_lubeOilPressureLow;
    int m_coolingWaterTempHigh;
    int m_overspeedLimit;

    // PID参数
    double m_pidKp;
    double m_pidKi;
    double m_pidKd;
};

#endif // BRIDGE_CONFIG_H
