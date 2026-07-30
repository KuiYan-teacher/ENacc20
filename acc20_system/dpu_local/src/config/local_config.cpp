#include "local_config.h"
#include "can_protocol.h"
#include <QDebug>

LocalConfig::LocalConfig(const QString &configPath, QObject *parent)
    : QObject(parent)
    , m_settings(new QSettings(configPath, QSettings::IniFormat, this))
{
    setDefaults();
}

void LocalConfig::setDefaults()
{
    // 节点标识（独立 LCP 节点）
    m_nodeId = static_cast<int>(NODE_LCP);
    m_nodeName = "Local Control Unit";
    m_nodeType = "LOCAL";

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

    // 机旁特有参数
    m_meiNodeId = 0x05;
    m_startAirMinPressure = 15; // bar（最低起动空气压力）
    m_startTimeout = 10000;     // ms（起动超时）
    m_reverseTimeout = 5000;    // ms（换向超时）
}

bool LocalConfig::load()
{
    qDebug() << "[LocalConfig] Loading configuration from" << m_settings->fileName();

    m_nodeId = m_settings->value("Node/ID", m_nodeId).toInt();
    if (m_nodeId != static_cast<int>(NODE_LCP)) {
        qWarning() << "[LocalConfig] LCP 节点 ID 必须为"
                   << static_cast<int>(NODE_LCP) << "，忽略配置值" << m_nodeId;
        m_nodeId = static_cast<int>(NODE_LCP);
    }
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

    m_meiNodeId = m_settings->value("LOCAL/MeiNodeId", m_meiNodeId).toInt();
    m_startAirMinPressure = m_settings->value("LOCAL/StartAirMinPressure",
                                              m_startAirMinPressure).toInt();
    m_startTimeout = m_settings->value("LOCAL/StartTimeout", m_startTimeout).toInt();
    m_reverseTimeout = m_settings->value("LOCAL/ReverseTimeout", m_reverseTimeout).toInt();

    emit configChanged();
    return true;
}

bool LocalConfig::save()
{
    qDebug() << "[LocalConfig] Saving configuration to" << m_settings->fileName();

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

    m_settings->setValue("LOCAL/MeiNodeId", m_meiNodeId);
    m_settings->setValue("LOCAL/StartAirMinPressure", m_startAirMinPressure);
    m_settings->setValue("LOCAL/StartTimeout", m_startTimeout);
    m_settings->setValue("LOCAL/ReverseTimeout", m_reverseTimeout);

    m_settings->sync();
    return true;
}
