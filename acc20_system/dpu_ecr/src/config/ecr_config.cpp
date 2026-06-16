#include "ecr_config.h"
#include <QDebug>

EcrConfig::EcrConfig(const QString &configPath, QObject *parent)
    : QObject(parent)
    , m_settings(new QSettings(configPath, QSettings::IniFormat, this))
{
    setDefaults();
}

void EcrConfig::setDefaults()
{
    // 节点标识（MPP节点）
    m_nodeId = 0x09;
    m_nodeName = "ECR Control Unit";
    m_nodeType = "ECR";

    // CAN通信
    m_can0Interface = "can0";
    m_can1Interface = "can1";
    m_canBaudRate = 250000;

    // 转速限制
    m_minStableRpm = -120;
    m_maxRpm = 120;
    m_criticalRpmLow = 40;
    m_criticalRpmHigh = 60;

    // 报警阈值
    m_lubeOilPressureLow = 2;   // bar
    m_coolingWaterTempHigh = 95; // C
    m_overspeedLimit = 132;     // rpm (110% 额定)

    // ECR特有参数
    m_pbtNodeId = 0x08;
    m_mppNodeId = 0x09;
    m_transferTimeout = 5000;
}

bool EcrConfig::load()
{
    qDebug() << "[EcrConfig] Loading configuration from" << m_settings->fileName();

    m_nodeId = m_settings->value("Node/ID", m_nodeId).toInt();
    m_nodeName = m_settings->value("Node/Name", m_nodeName).toString();
    m_nodeType = m_settings->value("Node/Type", m_nodeType).toString();

    m_can0Interface = m_settings->value("CAN/Interface0", m_can0Interface).toString();
    m_can1Interface = m_settings->value("CAN/Interface1", m_can1Interface).toString();
    m_canBaudRate = m_settings->value("CAN/BaudRate", m_canBaudRate).toInt();

    m_minStableRpm = m_settings->value("Limits/MinStableRpm", m_minStableRpm).toInt();
    m_maxRpm = m_settings->value("Limits/MaxRpm", m_maxRpm).toInt();
    m_criticalRpmLow = m_settings->value("Limits/CriticalRpmLow", m_criticalRpmLow).toInt();
    m_criticalRpmHigh = m_settings->value("Limits/CriticalRpmHigh", m_criticalRpmHigh).toInt();

    m_lubeOilPressureLow = m_settings->value("Alarms/LubeOilPressureLow",
                                             m_lubeOilPressureLow).toInt();
    m_coolingWaterTempHigh = m_settings->value("Alarms/CoolingWaterTempHigh",
                                               m_coolingWaterTempHigh).toInt();
    m_overspeedLimit = m_settings->value("Alarms/OverspeedLimit",
                                         m_overspeedLimit).toInt();

    m_pbtNodeId = m_settings->value("ECR/PbtNodeId", m_pbtNodeId).toInt();
    m_mppNodeId = m_settings->value("ECR/MppNodeId", m_mppNodeId).toInt();
    m_transferTimeout = m_settings->value("ECR/TransferTimeout", m_transferTimeout).toInt();

    emit configChanged();
    return true;
}

bool EcrConfig::save()
{
    qDebug() << "[EcrConfig] Saving configuration to" << m_settings->fileName();

    m_settings->setValue("Node/ID", m_nodeId);
    m_settings->setValue("Node/Name", m_nodeName);
    m_settings->setValue("Node/Type", m_nodeType);

    m_settings->setValue("CAN/Interface0", m_can0Interface);
    m_settings->setValue("CAN/Interface1", m_can1Interface);
    m_settings->setValue("CAN/BaudRate", m_canBaudRate);

    m_settings->setValue("Limits/MinStableRpm", m_minStableRpm);
    m_settings->setValue("Limits/MaxRpm", m_maxRpm);
    m_settings->setValue("Limits/CriticalRpmLow", m_criticalRpmLow);
    m_settings->setValue("Limits/CriticalRpmHigh", m_criticalRpmHigh);

    m_settings->setValue("Alarms/LubeOilPressureLow", m_lubeOilPressureLow);
    m_settings->setValue("Alarms/CoolingWaterTempHigh", m_coolingWaterTempHigh);
    m_settings->setValue("Alarms/OverspeedLimit", m_overspeedLimit);

    m_settings->setValue("ECR/PbtNodeId", m_pbtNodeId);
    m_settings->setValue("ECR/MppNodeId", m_mppNodeId);
    m_settings->setValue("ECR/TransferTimeout", m_transferTimeout);

    m_settings->sync();
    return true;
}
