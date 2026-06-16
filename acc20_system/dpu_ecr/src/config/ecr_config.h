#ifndef ECR_CONFIG_H
#define ECR_CONFIG_H

#include <QObject>
#include <QSettings>
#include <QString>

/// 集控室DPU配置管理
/// 管理集控室节点的所有可配置参数
class EcrConfig : public QObject {
    Q_OBJECT

public:
    explicit EcrConfig(const QString &configPath = "ecr_config.ini",
                       QObject *parent = nullptr);

    // ===================== 节点标识 =====================
    int nodeId() const { return m_nodeId; }
    QString nodeName() const { return m_nodeName; }
    QString nodeType() const { return m_nodeType; }

    // ===================== CAN通信 =====================
    QString can0Interface() const { return m_can0Interface; }
    QString can1Interface() const { return m_can1Interface; }
    int canBaudRate() const { return m_canBaudRate; }

    // ===================== 转速限制 =====================
    int minStableRpm() const { return m_minStableRpm; }
    int maxRpm() const { return m_maxRpm; }
    int criticalRpmLow() const { return m_criticalRpmLow; }
    int criticalRpmHigh() const { return m_criticalRpmHigh; }

    // ===================== 报警阈值 =====================
    int lubeOilPressureLow() const { return m_lubeOilPressureLow; }
    int coolingWaterTempHigh() const { return m_coolingWaterTempHigh; }
    int overspeedLimit() const { return m_overspeedLimit; }

    // ===================== ECR特有参数 =====================
    int pbtNodeId() const { return m_pbtNodeId; }
    int mppNodeId() const { return m_mppNodeId; }
    int transferTimeout() const { return m_transferTimeout; }

    // ===================== 操作 =====================
    bool load();
    bool save();
    void setDefaults();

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

    // 转速限制
    int m_minStableRpm;
    int m_maxRpm;
    int m_criticalRpmLow;
    int m_criticalRpmHigh;

    // 报警阈值
    int m_lubeOilPressureLow;
    int m_coolingWaterTempHigh;
    int m_overspeedLimit;

    // ECR特有参数
    int m_pbtNodeId;
    int m_mppNodeId;
    int m_transferTimeout;
};

#endif // ECR_CONFIG_H
