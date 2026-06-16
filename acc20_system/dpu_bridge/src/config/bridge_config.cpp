/*
 * @file bridge_config.cpp
 * @brief 驾驶台配置管理实现
 *
 * 从bridge_config.ini加载配置参数
 */
#include "bridge_config.h"
#include <QDebug>

BridgeConfig::BridgeConfig(const QString &configPath, QObject *parent)
    : QObject(parent)
    , m_settings(new QSettings(configPath, QSettings::IniFormat, this))
{
    setDefaults();
}

void BridgeConfig::setDefaults()
{
    // 节点标识（驾驶台DPU: NODE_ACP = 0x0A = 10）
    m_nodeId = 10;
    m_nodeName = "Bridge DPU";
    m_nodeType = "BRIDGE";

    // CAN通信
    m_can0Interface = "can0";
    m_can1Interface = "can1";
    m_canBaudRate = 250000;

    // Modbus通信
    m_modbusPort = "ttyS2";
    m_modbusBaudRate = 19200;

    // 转速限制
    m_minStableRpm = -120;
    m_maxRpm = 120;
    m_criticalRpmLow = 40;
    m_criticalRpmHigh = 60;

    // 报警阈值
    m_lubeOilPressureLow = 2;   // bar
    m_coolingWaterTempHigh = 95; // C
    m_overspeedLimit = 132;     // rpm (110% 额定)

    // PID参数
    m_pidKp = 1.5;
    m_pidKi = 0.05;
    m_pidKd = 0.1;
}

bool BridgeConfig::load()
{
    qDebug() << "[BridgeConfig] Loading configuration from" << m_settings->fileName();

    m_nodeId = m_settings->value("Node/ID", m_nodeId).toInt();
    m_nodeName = m_settings->value("Node/Name", m_nodeName).toString();
    m_nodeType = m_settings->value("Node/Type", m_nodeType).toString();

    m_can0Interface = m_settings->value("CAN/Interface0", m_can0Interface).toString();
    m_can1Interface = m_settings->value("CAN/Interface1", m_can1Interface).toString();
    m_canBaudRate = m_settings->value("CAN/BaudRate", m_canBaudRate).toInt();

    m_modbusPort = m_settings->value("Modbus/Port", m_modbusPort).toString();
    m_modbusBaudRate = m_settings->value("Modbus/BaudRate", m_modbusBaudRate).toInt();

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

    m_pidKp = m_settings->value("PID/Kp", m_pidKp).toDouble();
    m_pidKi = m_settings->value("PID/Ki", m_pidKi).toDouble();
    m_pidKd = m_settings->value("PID/Kd", m_pidKd).toDouble();

    emit configChanged();
    return true;
}

bool BridgeConfig::save()
{
    qDebug() << "[BridgeConfig] Saving configuration to" << m_settings->fileName();

    m_settings->setValue("Node/ID", m_nodeId);
    m_settings->setValue("Node/Name", m_nodeName);
    m_settings->setValue("Node/Type", m_nodeType);

    m_settings->setValue("CAN/Interface0", m_can0Interface);
    m_settings->setValue("CAN/Interface1", m_can1Interface);
    m_settings->setValue("CAN/BaudRate", m_canBaudRate);

    m_settings->setValue("Modbus/Port", m_modbusPort);
    m_settings->setValue("Modbus/BaudRate", m_modbusBaudRate);

    m_settings->setValue("Limits/MinStableRpm", m_minStableRpm);
    m_settings->setValue("Limits/MaxRpm", m_maxRpm);
    m_settings->setValue("Limits/CriticalRpmLow", m_criticalRpmLow);
    m_settings->setValue("Limits/CriticalRpmHigh", m_criticalRpmHigh);

    m_settings->setValue("Alarms/LubeOilPressureLow", m_lubeOilPressureLow);
    m_settings->setValue("Alarms/CoolingWaterTempHigh", m_coolingWaterTempHigh);
    m_settings->setValue("Alarms/OverspeedLimit", m_overspeedLimit);

    m_settings->setValue("PID/Kp", m_pidKp);
    m_settings->setValue("PID/Ki", m_pidKi);
    m_settings->setValue("PID/Kd", m_pidKd);

    m_settings->sync();
    return true;
}
