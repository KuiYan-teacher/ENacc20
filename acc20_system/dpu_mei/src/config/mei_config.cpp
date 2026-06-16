#include "mei_config.h"
#include <QDebug>

// ============================================================
// ACC20 主机接口DPU (MEI) 配置管理实现
// ============================================================

MeiConfig::MeiConfig(const QString &configPath, QObject *parent)
    : QObject(parent)
    , m_settings(new QSettings(configPath, QSettings::IniFormat, this))
{
    setDefaults();
}

void MeiConfig::setDefaults()
{
    // ---- 节点标识 ----
    m_nodeId  = NODE_MEI;
    m_nodeName = "Main Engine Interface Unit";
    m_nodeType = "MEI";

    // ---- CAN 通信 ----
    m_can0Interface = "can0";
    m_can1Interface = "can1";
    m_canBaudRate   = 250000;   // AC C20 标准波特率

    // ---- 主机控制参数 ----
    m_startTimeout               = 30;   // 起动超时 30 秒
    m_maxStartAttempts           = 3;    // 最大连续起动 3 次
    m_startAirPressureThreshold  = 15;   // 起动空气压力阈值 15 bar
    m_reversingTimeout           = 15;   // 换向超时 15 秒
    m_runningRpmThreshold        = 20;   // 判定运转转速 20 rpm

    // ---- 报警阈值 ----
    m_lubeOilPressureLow   = 2;    // 滑油低压报警 2 bar
    m_coolingWaterTempHigh = 95;   // 缸套水高温报警 95 deg C
    m_startAirPressureMin  = 15;   // 起动空气最低压力 15 bar

    // ---- 定时参数 ----
    m_dataRefreshMs = 100;  // 数据刷新周期 100ms
    m_heartbeatMs   = 100;  // 心跳间隔 100ms
}

bool MeiConfig::load()
{
    qDebug() << "[MEI-Config] 从文件加载配置:" << m_settings->fileName();

    // ---- 节点标识 ----
    m_nodeId  = static_cast<DpuNodeId>(
        m_settings->value("Node/ID", static_cast<int>(m_nodeId)).toInt());
    m_nodeName = m_settings->value("Node/Name", m_nodeName).toString();
    m_nodeType = m_settings->value("Node/Type", m_nodeType).toString();

    // ---- CAN 通信 ----
    m_can0Interface = m_settings->value("CAN/Interface0", m_can0Interface).toString();
    m_can1Interface = m_settings->value("CAN/Interface1", m_can1Interface).toString();
    m_canBaudRate   = m_settings->value("CAN/BaudRate", m_canBaudRate).toInt();

    // ---- 主机控制参数 ----
    m_startTimeout = m_settings->value(
        "Engine/StartTimeout", m_startTimeout).toInt();
    m_maxStartAttempts = m_settings->value(
        "Engine/MaxStartAttempts", m_maxStartAttempts).toInt();
    m_startAirPressureThreshold = m_settings->value(
        "Engine/StartAirPressureThreshold", m_startAirPressureThreshold).toInt();
    m_reversingTimeout = m_settings->value(
        "Engine/ReversingTimeout", m_reversingTimeout).toInt();
    m_runningRpmThreshold = m_settings->value(
        "Engine/RunningRpmThreshold", m_runningRpmThreshold).toInt();

    // ---- 报警阈值 ----
    m_lubeOilPressureLow = m_settings->value(
        "Alarms/LubeOilPressureLow", m_lubeOilPressureLow).toInt();
    m_coolingWaterTempHigh = m_settings->value(
        "Alarms/CoolingWaterTempHigh", m_coolingWaterTempHigh).toInt();
    m_startAirPressureMin = m_settings->value(
        "Alarms/StartAirPressureMin", m_startAirPressureMin).toInt();

    // ---- 定时参数 ----
    m_dataRefreshMs = m_settings->value(
        "Timing/DataRefreshMs", m_dataRefreshMs).toInt();
    m_heartbeatMs = m_settings->value(
        "Timing/HeartbeatMs", m_heartbeatMs).toInt();

    qDebug() << "[MEI-Config] 加载完成: 节点=" << m_nodeName
             << "CAN0=" << m_can0Interface
             << "波特率=" << m_canBaudRate
             << "起动超时=" << m_startTimeout << "s"
             << "最大起动次数=" << m_maxStartAttempts;

    emit configChanged();
    return true;
}

bool MeiConfig::save()
{
    qDebug() << "[MEI-Config] 保存配置到:" << m_settings->fileName();

    // ---- 节点标识 ----
    m_settings->setValue("Node/ID", static_cast<int>(m_nodeId));
    m_settings->setValue("Node/Name", m_nodeName);
    m_settings->setValue("Node/Type", m_nodeType);

    // ---- CAN 通信 ----
    m_settings->setValue("CAN/Interface0", m_can0Interface);
    m_settings->setValue("CAN/Interface1", m_can1Interface);
    m_settings->setValue("CAN/BaudRate", m_canBaudRate);

    // ---- 主机控制参数 ----
    m_settings->setValue("Engine/StartTimeout", m_startTimeout);
    m_settings->setValue("Engine/MaxStartAttempts", m_maxStartAttempts);
    m_settings->setValue("Engine/StartAirPressureThreshold", m_startAirPressureThreshold);
    m_settings->setValue("Engine/ReversingTimeout", m_reversingTimeout);
    m_settings->setValue("Engine/RunningRpmThreshold", m_runningRpmThreshold);

    // ---- 报警阈值 ----
    m_settings->setValue("Alarms/LubeOilPressureLow", m_lubeOilPressureLow);
    m_settings->setValue("Alarms/CoolingWaterTempHigh", m_coolingWaterTempHigh);
    m_settings->setValue("Alarms/StartAirPressureMin", m_startAirPressureMin);

    // ---- 定时参数 ----
    m_settings->setValue("Timing/DataRefreshMs", m_dataRefreshMs);
    m_settings->setValue("Timing/HeartbeatMs", m_heartbeatMs);

    m_settings->sync();
    return true;
}
