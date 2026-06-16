#include "app_config.h"
#include <QDebug>

// ============================================================
// ACC20 应用配置管理实现
// ============================================================

AppConfig::AppConfig(const QString &configPath, QObject *parent)
    : QObject(parent)
    , m_settings(new QSettings(configPath, QSettings::IniFormat, this))
{
    setDefaults();
}

void AppConfig::setDefaults()
{
    // ---- 节点标识 ----
    m_nodeId  = NODE_ACP;
    m_nodeName = "AutoChief Control Panel";
    m_nodeType = "ACP";

    // ---- CAN 通信 ----
    m_can0Interface = "can0";
    m_can1Interface = "can1";
    m_canBaudRate   = 250000;   // AC C20 标准波特率

    // ---- 心跳参数 ----
    m_heartbeatIntervalMs = 100;  // 心跳发送间隔 (ms)
    m_heartbeatTimeoutMs  = 300;  // 心跳超时阈值 (ms)

    // ---- 转速限制 ----
    m_minStableRpm    = -120;  // 最低稳定转速
    m_maxRpm          = 120;   // 最高转速
    m_criticalRpmLow  = 40;    // 临界转速区下限
    m_criticalRpmHigh = 60;    // 临界转速区上限

    // ---- 报警阈值 ----
    m_lubeOilPressureLow   = 2;    // 滑油低压报警 (bar)
    m_coolingWaterTempHigh = 95;   // 缸套水高温报警 (deg C)
    m_overspeedLimit       = 132;  // 超速保护 (110% 额定转速)
    m_startAirPressureMin  = 15;   // 起动空气最低压力 (bar)

    // ---- PID 参数 ----
    m_pidKp = 1.5;
    m_pidKi = 0.05;
    m_pidKd = 0.1;

    // ---- 数据刷新周期 ----
    m_dataRefreshIntervalMs = 50;  // 50ms (20Hz)
}

bool AppConfig::load()
{
    qDebug() << "[Config] 从文件加载配置:" << m_settings->fileName();

    // ---- 节点标识 ----
    m_nodeId  = static_cast<DpuNodeId>(
        m_settings->value("Node/ID", static_cast<int>(m_nodeId)).toInt());
    m_nodeName = m_settings->value("Node/Name", m_nodeName).toString();
    m_nodeType = m_settings->value("Node/Type", m_nodeType).toString();

    // ---- CAN 通信 ----
    m_can0Interface = m_settings->value("CAN/Interface0", m_can0Interface).toString();
    m_can1Interface = m_settings->value("CAN/Interface1", m_can1Interface).toString();
    m_canBaudRate   = m_settings->value("CAN/BaudRate", m_canBaudRate).toInt();

    // ---- 心跳参数 ----
    m_heartbeatIntervalMs = m_settings->value(
        "Heartbeat/IntervalMs", m_heartbeatIntervalMs).toInt();
    m_heartbeatTimeoutMs = m_settings->value(
        "Heartbeat/TimeoutMs", m_heartbeatTimeoutMs).toInt();

    // ---- 转速限制 ----
    m_minStableRpm    = m_settings->value("Limits/MinStableRpm", m_minStableRpm).toInt();
    m_maxRpm          = m_settings->value("Limits/MaxRpm", m_maxRpm).toInt();
    m_criticalRpmLow  = m_settings->value("Limits/CriticalRpmLow", m_criticalRpmLow).toInt();
    m_criticalRpmHigh = m_settings->value("Limits/CriticalRpmHigh", m_criticalRpmHigh).toInt();

    // ---- 报警阈值 ----
    m_lubeOilPressureLow = m_settings->value(
        "Alarms/LubeOilPressureLow", m_lubeOilPressureLow).toInt();
    m_coolingWaterTempHigh = m_settings->value(
        "Alarms/CoolingWaterTempHigh", m_coolingWaterTempHigh).toInt();
    m_overspeedLimit = m_settings->value(
        "Alarms/OverspeedLimit", m_overspeedLimit).toInt();
    m_startAirPressureMin = m_settings->value(
        "Alarms/StartAirPressureMin", m_startAirPressureMin).toInt();

    // ---- PID 参数 ----
    m_pidKp = m_settings->value("PID/Kp", m_pidKp).toDouble();
    m_pidKi = m_settings->value("PID/Ki", m_pidKi).toDouble();
    m_pidKd = m_settings->value("PID/Kd", m_pidKd).toDouble();

    // ---- 数据刷新周期 ----
    m_dataRefreshIntervalMs = m_settings->value(
        "Timing/DataRefreshMs", m_dataRefreshIntervalMs).toInt();

    qDebug() << "[Config] 加载完成: 节点=" << m_nodeName
             << "CAN0=" << m_can0Interface
             << "波特率=" << m_canBaudRate;

    emit configChanged();
    return true;
}

bool AppConfig::save()
{
    qDebug() << "[Config] 保存配置到:" << m_settings->fileName();

    // ---- 节点标识 ----
    m_settings->setValue("Node/ID", static_cast<int>(m_nodeId));
    m_settings->setValue("Node/Name", m_nodeName);
    m_settings->setValue("Node/Type", m_nodeType);

    // ---- CAN 通信 ----
    m_settings->setValue("CAN/Interface0", m_can0Interface);
    m_settings->setValue("CAN/Interface1", m_can1Interface);
    m_settings->setValue("CAN/BaudRate", m_canBaudRate);

    // ---- 心跳参数 ----
    m_settings->setValue("Heartbeat/IntervalMs", m_heartbeatIntervalMs);
    m_settings->setValue("Heartbeat/TimeoutMs", m_heartbeatTimeoutMs);

    // ---- 转速限制 ----
    m_settings->setValue("Limits/MinStableRpm", m_minStableRpm);
    m_settings->setValue("Limits/MaxRpm", m_maxRpm);
    m_settings->setValue("Limits/CriticalRpmLow", m_criticalRpmLow);
    m_settings->setValue("Limits/CriticalRpmHigh", m_criticalRpmHigh);

    // ---- 报警阈值 ----
    m_settings->setValue("Alarms/LubeOilPressureLow", m_lubeOilPressureLow);
    m_settings->setValue("Alarms/CoolingWaterTempHigh", m_coolingWaterTempHigh);
    m_settings->setValue("Alarms/OverspeedLimit", m_overspeedLimit);
    m_settings->setValue("Alarms/StartAirPressureMin", m_startAirPressureMin);

    // ---- PID 参数 ----
    m_settings->setValue("PID/Kp", m_pidKp);
    m_settings->setValue("PID/Ki", m_pidKi);
    m_settings->setValue("PID/Kd", m_pidKd);

    // ---- 数据刷新周期 ----
    m_settings->setValue("Timing/DataRefreshMs", m_dataRefreshIntervalMs);

    m_settings->sync();
    return true;
}
