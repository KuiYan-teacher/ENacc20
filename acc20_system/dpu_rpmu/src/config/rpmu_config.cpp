/*
 * @file rpmu_config.cpp
 * @brief 转速检测DPU配置管理实现
 *
 * 从rpmu_config.ini加载配置参数
 */
#include "rpmu_config.h"
#include <QDebug>

// ============================================================
// 构造/析构
// ============================================================

RpmuConfig::RpmuConfig(const QString &configPath, QObject *parent)
    : QObject(parent)
    , m_settings(new QSettings(configPath, QSettings::IniFormat, this))
{
    setDefaults();
}

// ============================================================
// 默认值
// ============================================================

void RpmuConfig::setDefaults()
{
    // ---- 节点标识 (默认RPMU1) ----
    m_nodeId  = NODE_RPMU1;
    m_nodeName = "RPM Detector Unit 1";
    m_nodeType = "RPMU";

    // ---- CAN 通信 ----
    m_can0Interface = "can0";
    m_can1Interface = "can1";
    m_canBaudRate   = 250000;

    // ---- 传感器参数 ----
    m_pulsesPerRev          = 60;    ///< 每转60个脉冲
    m_samplePeriod          = 100;   ///< 100ms采样周期
    m_directionDetect       = true;  ///< 启用方向检测
    m_suddenChangeThreshold = 50;    ///< 转速突变阈值 50rpm/s

    // ---- 滤波参数 ----
    m_filterAlpha = 0.3;  ///< 一阶低通滤波器系数

    // ---- 定时参数 ----
    m_heartbeatInterval = 100;  ///< 心跳间隔 100ms
    m_rpmDataInterval   = 100;  ///< 转速数据周期 100ms
    m_statusInterval    = 500;  ///< 状态数据周期 500ms
}

// ============================================================
// 加载配置
// ============================================================

bool RpmuConfig::load()
{
    qDebug() << "[RPMU-Config] 从文件加载配置:" << m_settings->fileName();

    // ---- 节点标识 ----
    int nodeIdValue = m_settings->value("Node/ID", static_cast<int>(m_nodeId)).toInt();
    // 验证节点ID: 只允许 RPMU1(0x02) 或 RPMU2(0x03)
    if (nodeIdValue == static_cast<int>(NODE_RPMU1) ||
        nodeIdValue == static_cast<int>(NODE_RPMU2)) {
        m_nodeId = static_cast<DpuNodeId>(nodeIdValue);
    } else {
        qWarning() << "[RPMU-Config] 无效的节点ID:" << nodeIdValue
                   << "使用默认值 NODE_RPMU1";
        m_nodeId = NODE_RPMU1;
    }
    m_nodeName = m_settings->value("Node/Name", m_nodeName).toString();
    m_nodeType = m_settings->value("Node/Type", m_nodeType).toString();

    // ---- CAN 通信 ----
    m_can0Interface = m_settings->value("CAN/Interface0", m_can0Interface).toString();
    m_can1Interface = m_settings->value("CAN/Interface1", m_can1Interface).toString();
    m_canBaudRate   = m_settings->value("CAN/BaudRate", m_canBaudRate).toInt();

    // ---- 传感器参数 ----
    m_pulsesPerRev = m_settings->value(
        "Sensor/PulsesPerRev", m_pulsesPerRev).toInt();
    m_samplePeriod = m_settings->value(
        "Sensor/SamplePeriod", m_samplePeriod).toInt();
    m_directionDetect = m_settings->value(
        "Sensor/DirectionDetect", m_directionDetect).toBool();
    m_suddenChangeThreshold = m_settings->value(
        "Sensor/SuddenChangeThreshold", m_suddenChangeThreshold).toInt();

    // ---- 滤波参数 ----
    m_filterAlpha = m_settings->value(
        "Filter/Alpha", m_filterAlpha).toDouble();

    // ---- 定时参数 ----
    m_heartbeatInterval = m_settings->value(
        "Timing/HeartbeatInterval", m_heartbeatInterval).toInt();
    m_rpmDataInterval = m_settings->value(
        "Timing/RpmDataInterval", m_rpmDataInterval).toInt();
    m_statusInterval = m_settings->value(
        "Timing/StatusInterval", m_statusInterval).toInt();

    qDebug() << "[RPMU-Config] 加载完成: 节点=" << m_nodeName
             << "ID=" << static_cast<int>(m_nodeId)
             << "CAN0=" << m_can0Interface
             << "每转脉冲=" << m_pulsesPerRev
             << "采样周期=" << m_samplePeriod << "ms"
             << "滤波系数=" << m_filterAlpha;

    emit configChanged();
    return true;
}

// ============================================================
// 保存配置
// ============================================================

bool RpmuConfig::save()
{
    qDebug() << "[RPMU-Config] 保存配置到:" << m_settings->fileName();

    // ---- 节点标识 ----
    m_settings->setValue("Node/ID", static_cast<int>(m_nodeId));
    m_settings->setValue("Node/Name", m_nodeName);
    m_settings->setValue("Node/Type", m_nodeType);

    // ---- CAN 通信 ----
    m_settings->setValue("CAN/Interface0", m_can0Interface);
    m_settings->setValue("CAN/Interface1", m_can1Interface);
    m_settings->setValue("CAN/BaudRate", m_canBaudRate);

    // ---- 传感器参数 ----
    m_settings->setValue("Sensor/PulsesPerRev", m_pulsesPerRev);
    m_settings->setValue("Sensor/SamplePeriod", m_samplePeriod);
    m_settings->setValue("Sensor/DirectionDetect", m_directionDetect);
    m_settings->setValue("Sensor/SuddenChangeThreshold", m_suddenChangeThreshold);

    // ---- 滤波参数 ----
    m_settings->setValue("Filter/Alpha", m_filterAlpha);

    // ---- 定时参数 ----
    m_settings->setValue("Timing/HeartbeatInterval", m_heartbeatInterval);
    m_settings->setValue("Timing/RpmDataInterval", m_rpmDataInterval);
    m_settings->setValue("Timing/StatusInterval", m_statusInterval);

    m_settings->sync();
    return true;
}
