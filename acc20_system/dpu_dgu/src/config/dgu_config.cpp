#include "dgu_config.h"
#include <QDebug>

// ============================================================
// ACC20 数字调速器DPU (DGU) 配置管理实现
// ============================================================

DguConfig::DguConfig(const QString &configPath, QObject *parent)
    : QObject(parent)
    , m_settings(new QSettings(configPath, QSettings::IniFormat, this))
{
    setDefaults();
}

void DguConfig::setDefaults()
{
    // ---- 节点标识 ----
    m_nodeId  = NODE_DGU;
    m_nodeName = "Digital Governor Unit";
    m_nodeType = "DGU";

    // ---- CAN 通信 ----
    m_can0Interface = "can0";
    m_can1Interface = "can1";
    m_canBaudRate   = 250000;

    // ---- PID 参数 ----
    m_pidKp             = 1.5;
    m_pidKi             = 0.05;
    m_pidKd             = 0.1;
    m_pidOutputMin      = 0.0;
    m_pidOutputMax      = 100.0;
    m_pidSampleTimeMs   = 50.0;
    m_pidIntegralLimit  = 50.0;

    // ---- 转速限制 ----
    m_minStableRpm      = -120;
    m_maxRpm            = 120;
    m_criticalRpmLow     = 40;
    m_criticalRpmHigh    = 60;
    m_slowDownLimit      = 90;
    m_chiefEngineerLimit = 110;
    m_manualLimit        = 100;

    // ---- 定时参数 ----
    m_dataRefreshMs = 50;
    m_heartbeatMs   = 100;
}

bool DguConfig::load()
{
    qDebug() << "[DGU-Config] 从文件加载配置:" << m_settings->fileName();

    // ---- 节点标识 ----
    m_nodeId  = static_cast<DpuNodeId>(
        m_settings->value("Node/ID", static_cast<int>(m_nodeId)).toInt());
    m_nodeName = m_settings->value("Node/Name", m_nodeName).toString();
    m_nodeType = m_settings->value("Node/Type", m_nodeType).toString();

    // ---- CAN 通信 ----
    m_can0Interface = m_settings->value("CAN/Interface0", m_can0Interface).toString();
    m_can1Interface = m_settings->value("CAN/Interface1", m_can1Interface).toString();
    m_canBaudRate   = m_settings->value("CAN/BaudRate", m_canBaudRate).toInt();

    // ---- PID 参数 ----
    m_pidKp = m_settings->value("PID/Kp", m_pidKp).toDouble();
    m_pidKi = m_settings->value("PID/Ki", m_pidKi).toDouble();
    m_pidKd = m_settings->value("PID/Kd", m_pidKd).toDouble();
    m_pidOutputMin = m_settings->value("PID/OutputMin", m_pidOutputMin).toDouble();
    m_pidOutputMax = m_settings->value("PID/OutputMax", m_pidOutputMax).toDouble();
    m_pidSampleTimeMs = m_settings->value("PID/SampleTimeMs", m_pidSampleTimeMs).toDouble();
    m_pidIntegralLimit = m_settings->value("PID/IntegralLimit", m_pidIntegralLimit).toDouble();

    // ---- 转速限制 ----
    m_minStableRpm = m_settings->value("Limits/MinStableRpm", m_minStableRpm).toInt();
    m_maxRpm = m_settings->value("Limits/MaxRpm", m_maxRpm).toInt();
    m_criticalRpmLow = m_settings->value("Limits/CriticalRpmLow", m_criticalRpmLow).toInt();
    m_criticalRpmHigh = m_settings->value("Limits/CriticalRpmHigh", m_criticalRpmHigh).toInt();
    m_slowDownLimit = m_settings->value("Limits/SlowDownLimit", m_slowDownLimit).toInt();
    m_chiefEngineerLimit = m_settings->value("Limits/ChiefEngineerLimit", m_chiefEngineerLimit).toInt();
    m_manualLimit = m_settings->value("Limits/ManualLimit", m_manualLimit).toInt();

    // ---- 定时参数 ----
    m_dataRefreshMs = m_settings->value("Timing/DataRefreshMs", m_dataRefreshMs).toInt();
    m_heartbeatMs = m_settings->value("Timing/HeartbeatMs", m_heartbeatMs).toInt();

    qDebug() << "[DGU-Config] 加载完成: 节点=" << m_nodeName
             << "PID: Kp=" << m_pidKp << "Ki=" << m_pidKi << "Kd=" << m_pidKd
             << "临界转速区:" << m_criticalRpmLow << "-" << m_criticalRpmHigh;

    emit configChanged();
    return true;
}

bool DguConfig::save()
{
    qDebug() << "[DGU-Config] 保存配置到:" << m_settings->fileName();

    // ---- 节点标识 ----
    m_settings->setValue("Node/ID", static_cast<int>(m_nodeId));
    m_settings->setValue("Node/Name", m_nodeName);
    m_settings->setValue("Node/Type", m_nodeType);

    // ---- CAN 通信 ----
    m_settings->setValue("CAN/Interface0", m_can0Interface);
    m_settings->setValue("CAN/Interface1", m_can1Interface);
    m_settings->setValue("CAN/BaudRate", m_canBaudRate);

    // ---- PID 参数 ----
    m_settings->setValue("PID/Kp", m_pidKp);
    m_settings->setValue("PID/Ki", m_pidKi);
    m_settings->setValue("PID/Kd", m_pidKd);
    m_settings->setValue("PID/OutputMin", m_pidOutputMin);
    m_settings->setValue("PID/OutputMax", m_pidOutputMax);
    m_settings->setValue("PID/SampleTimeMs", m_pidSampleTimeMs);
    m_settings->setValue("PID/IntegralLimit", m_pidIntegralLimit);

    // ---- 转速限制 ----
    m_settings->setValue("Limits/MinStableRpm", m_minStableRpm);
    m_settings->setValue("Limits/MaxRpm", m_maxRpm);
    m_settings->setValue("Limits/CriticalRpmLow", m_criticalRpmLow);
    m_settings->setValue("Limits/CriticalRpmHigh", m_criticalRpmHigh);
    m_settings->setValue("Limits/SlowDownLimit", m_slowDownLimit);
    m_settings->setValue("Limits/ChiefEngineerLimit", m_chiefEngineerLimit);
    m_settings->setValue("Limits/ManualLimit", m_manualLimit);

    // ---- 定时参数 ----
    m_settings->setValue("Timing/DataRefreshMs", m_dataRefreshMs);
    m_settings->setValue("Timing/HeartbeatMs", m_heartbeatMs);

    m_settings->sync();
    return true;
}
