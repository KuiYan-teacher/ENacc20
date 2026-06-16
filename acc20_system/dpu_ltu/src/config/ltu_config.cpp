/*
 * @file ltu_config.cpp
 * @brief 车钟DPU配置管理实现
 *
 * 从ltu_config.ini加载配置参数
 */
#include "ltu_config.h"
#include <QDebug>

// ============================================================
// 构造/析构
// ============================================================

LtuConfig::LtuConfig(const QString &configPath, QObject *parent)
    : QObject(parent)
    , m_settings(new QSettings(configPath, QSettings::IniFormat, this))
{
    setDefaults();
}

// ============================================================
// 默认值
// ============================================================

void LtuConfig::setDefaults()
{
    // ---- 节点标识 (主车钟: NODE_LTU = 0x06 = 6) ----
    m_nodeId  = 6;
    m_nodeName = "Lever Telegraph Unit";
    m_nodeType = "LTU";

    // ---- CAN通信 ----
    m_can0Interface = "can0";
    m_can1Interface = "can1";
    m_canBaudRate   = 250000;   // AC C20 标准波特率

    // ---- 编码器参数 ----
    m_encoderType = "analog";   // 模拟量输入
    m_voltageMin  = 0.0;        // 0V
    m_voltageMax  = 10.0;       // 10V
    m_inputMode   = "voltage";  // 电压模式
    m_hysteresis  = 3;          // 滞回阈值 (rpm)

    // ---- 定时参数 ----
    m_telegraphIntervalMs = 50;  // 车钟数据发送周期 50ms (20Hz)
    m_sampleIntervalMs   = 10;  // 手柄采样周期 10ms (100Hz)
    m_heartbeatIntervalMs = 100; // 心跳发送间隔 100ms

    // ---- 按钮配置 ----
    m_hasBridgeButton       = true;
    m_hasEcrButton          = true;
    m_hasLocalButton        = true;
    m_hasAuxButtons          = true;
    m_hasEmergencyStop      = true;
    m_hasWrongWayIndicator  = true;
}

// ============================================================
// 加载配置
// ============================================================

bool LtuConfig::load()
{
    qDebug() << "[LtuConfig] 从文件加载配置:" << m_settings->fileName();

    // ---- 节点标识 ----
    m_nodeId  = m_settings->value("Node/ID", m_nodeId).toInt();
    m_nodeName = m_settings->value("Node/Name", m_nodeName).toString();
    m_nodeType = m_settings->value("Node/Type", m_nodeType).toString();

    // ---- CAN通信 ----
    m_can0Interface = m_settings->value("CAN/Interface0", m_can0Interface).toString();
    m_can1Interface = m_settings->value("CAN/Interface1", m_can1Interface).toString();
    m_canBaudRate   = m_settings->value("CAN/BaudRate", m_canBaudRate).toInt();

    // ---- 编码器参数 ----
    m_encoderType = m_settings->value("Encoder/Type", m_encoderType).toString();
    m_voltageMin  = m_settings->value("Encoder/VoltageMin", m_voltageMin).toDouble();
    m_voltageMax  = m_settings->value("Encoder/VoltageMax", m_voltageMax).toDouble();
    m_inputMode   = m_settings->value("Encoder/InputMode", m_inputMode).toString();
    m_hysteresis  = m_settings->value("Encoder/Hysteresis", m_hysteresis).toInt();

    // ---- 定时参数 ----
    m_telegraphIntervalMs = m_settings->value(
        "Timing/TelegraphIntervalMs", m_telegraphIntervalMs).toInt();
    m_sampleIntervalMs = m_settings->value(
        "Timing/SampleIntervalMs", m_sampleIntervalMs).toInt();
    m_heartbeatIntervalMs = m_settings->value(
        "Heartbeat/IntervalMs", m_heartbeatIntervalMs).toInt();

    // ---- 按钮配置 ----
    m_hasBridgeButton = m_settings->value(
        "Buttons/HasBridgeButton", m_hasBridgeButton).toBool();
    m_hasEcrButton = m_settings->value(
        "Buttons/HasEcrButton", m_hasEcrButton).toBool();
    m_hasLocalButton = m_settings->value(
        "Buttons/HasLocalButton", m_hasLocalButton).toBool();
    m_hasAuxButtons = m_settings->value(
        "Buttons/HasAuxButtons", m_hasAuxButtons).toBool();
    m_hasEmergencyStop = m_settings->value(
        "Buttons/HasEmergencyStop", m_hasEmergencyStop).toBool();
    m_hasWrongWayIndicator = m_settings->value(
        "Buttons/HasWrongWayIndicator", m_hasWrongWayIndicator).toBool();

    qDebug() << "[LtuConfig] 加载完成: 节点=" << m_nodeName
             << "(ID:" << m_nodeId << ")"
             << "CAN0=" << m_can0Interface
             << "编码器=" << m_encoderType
             << "发送周期=" << m_telegraphIntervalMs << "ms";

    emit configChanged();
    return true;
}

// ============================================================
// 保存配置
// ============================================================

bool LtuConfig::save()
{
    qDebug() << "[LtuConfig] 保存配置到:" << m_settings->fileName();

    // ---- 节点标识 ----
    m_settings->setValue("Node/ID", m_nodeId);
    m_settings->setValue("Node/Name", m_nodeName);
    m_settings->setValue("Node/Type", m_nodeType);

    // ---- CAN通信 ----
    m_settings->setValue("CAN/Interface0", m_can0Interface);
    m_settings->setValue("CAN/Interface1", m_can1Interface);
    m_settings->setValue("CAN/BaudRate", m_canBaudRate);

    // ---- 编码器参数 ----
    m_settings->setValue("Encoder/Type", m_encoderType);
    m_settings->setValue("Encoder/VoltageMin", m_voltageMin);
    m_settings->setValue("Encoder/VoltageMax", m_voltageMax);
    m_settings->setValue("Encoder/InputMode", m_inputMode);
    m_settings->setValue("Encoder/Hysteresis", m_hysteresis);

    // ---- 定时参数 ----
    m_settings->setValue("Timing/TelegraphIntervalMs", m_telegraphIntervalMs);
    m_settings->setValue("Timing/SampleIntervalMs", m_sampleIntervalMs);
    m_settings->setValue("Heartbeat/IntervalMs", m_heartbeatIntervalMs);

    // ---- 按钮配置 ----
    m_settings->setValue("Buttons/HasBridgeButton", m_hasBridgeButton);
    m_settings->setValue("Buttons/HasEcrButton", m_hasEcrButton);
    m_settings->setValue("Buttons/HasLocalButton", m_hasLocalButton);
    m_settings->setValue("Buttons/HasAuxButtons", m_hasAuxButtons);
    m_settings->setValue("Buttons/HasEmergencyStop", m_hasEmergencyStop);
    m_settings->setValue("Buttons/HasWrongWayIndicator", m_hasWrongWayIndicator);

    m_settings->sync();
    return true;
}
