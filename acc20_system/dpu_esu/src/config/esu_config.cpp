/*
 * @file esu_config.cpp
 * @brief 主机安全单元配置管理实现
 *
 * 从esu_config.ini加载配置参数
 */
#include "esu_config.h"
#include <QDebug>

// ============================================================
// 构造/析构
// ============================================================

EsuConfig::EsuConfig(const QString &configPath, QObject *parent)
    : QObject(parent)
    , m_settings(new QSettings(configPath, QSettings::IniFormat, this))
{
    setDefaults();
}

// ============================================================
// 默认值
// ============================================================

void EsuConfig::setDefaults()
{
    // ---- 节点标识 ----
    m_nodeId  = NODE_ESU;
    m_nodeName = "Engine Safety Unit";
    m_nodeType = "ESU";

    // ---- CAN 通信 ----
    m_can0Interface = "can0";
    m_can1Interface = "can1";
    m_canBaudRate   = 250000;

    // ---- 安全参数阈值 (对标 AC C20 安全系统) ----
    // 滑油压力低 (SHUT_DOWN, 阈值2.0bar, 延时5秒)
    m_lubeOilPressureLow      = 2.0;
    m_lubeOilPressureLowDelay = 5;

    // 冷却水温度高 (SLOW_DOWN, 阈值95C, 延时10秒)
    m_coolingWaterTempHigh      = 95.0;
    m_coolingWaterTempHighDelay = 10;

    // 超速 (SHUT_DOWN, 阈值132rpm, 延时0秒-立即)
    m_overspeedLimit = 132;
    m_overspeedDelay = 0;

    // 排气温度高 (SLOW_DOWN, 阈值450C, 延时15秒)
    m_exhaustTempHigh      = 450.0;
    m_exhaustTempHighDelay = 15;

    // 油雾浓度高 (SHUT_DOWN, 阈值0.5mg/L, 延时5秒)
    m_oilMistDensityHigh      = 0.5;
    m_oilMistDensityHighDelay = 5;

    // 推力轴承温度高 (SLOW_DOWN, 阈值85C, 延时10秒)
    m_thrustBearingTempHigh      = 85.0;
    m_thrustBearingTempHighDelay = 10;

    // ---- 报警参数 ----
    m_slowDownCancelWindow = 30;  ///< 降速取消窗口 (秒)
    m_shutDownCancelWindow = 30;  ///< 停车取消窗口 (秒)

    // ---- 定时参数 ----
    m_safetyCheckInterval  = 50;   ///< 安全参数检查周期 (ms)
    m_heartbeatInterval    = 100;  ///< 心跳发送间隔 (ms)
    m_dataRefreshInterval  = 500;  ///< 数据刷新周期 (ms)

    // 构建安全参数列表
    buildSafetyParams();
}

// ============================================================
// 加载配置
// ============================================================

bool EsuConfig::load()
{
    qDebug() << "[ESU-Config] 从文件加载配置:" << m_settings->fileName();

    // ---- 节点标识 ----
    m_nodeId  = static_cast<DpuNodeId>(
        m_settings->value("Node/ID", static_cast<int>(m_nodeId)).toInt());
    m_nodeName = m_settings->value("Node/Name", m_nodeName).toString();
    m_nodeType = m_settings->value("Node/Type", m_nodeType).toString();

    // ---- CAN 通信 ----
    m_can0Interface = m_settings->value("CAN/Interface0", m_can0Interface).toString();
    m_can1Interface = m_settings->value("CAN/Interface1", m_can1Interface).toString();
    m_canBaudRate   = m_settings->value("CAN/BaudRate", m_canBaudRate).toInt();

    // ---- 安全参数阈值 ----
    m_lubeOilPressureLow = m_settings->value(
        "Safety/LubeOilPressureLow", m_lubeOilPressureLow).toDouble();
    m_lubeOilPressureLowDelay = m_settings->value(
        "Safety/LubeOilPressureLowDelay", m_lubeOilPressureLowDelay).toInt();

    m_coolingWaterTempHigh = m_settings->value(
        "Safety/CoolingWaterTempHigh", m_coolingWaterTempHigh).toDouble();
    m_coolingWaterTempHighDelay = m_settings->value(
        "Safety/CoolingWaterTempHighDelay", m_coolingWaterTempHighDelay).toInt();

    m_overspeedLimit = m_settings->value(
        "Safety/OverspeedLimit", m_overspeedLimit).toInt();
    m_overspeedDelay = m_settings->value(
        "Safety/OverspeedDelay", m_overspeedDelay).toInt();

    m_exhaustTempHigh = m_settings->value(
        "Safety/ExhaustTempHigh", m_exhaustTempHigh).toDouble();
    m_exhaustTempHighDelay = m_settings->value(
        "Safety/ExhaustTempHighDelay", m_exhaustTempHighDelay).toInt();

    m_oilMistDensityHigh = m_settings->value(
        "Safety/OilMistDensityHigh", m_oilMistDensityHigh).toDouble();
    m_oilMistDensityHighDelay = m_settings->value(
        "Safety/OilMistDensityHighDelay", m_oilMistDensityHighDelay).toInt();

    m_thrustBearingTempHigh = m_settings->value(
        "Safety/ThrustBearingTempHigh", m_thrustBearingTempHigh).toDouble();
    m_thrustBearingTempHighDelay = m_settings->value(
        "Safety/ThrustBearingTempHighDelay", m_thrustBearingTempHighDelay).toInt();

    // ---- 报警参数 ----
    m_slowDownCancelWindow = m_settings->value(
        "Alarms/SlowDownCancelWindow", m_slowDownCancelWindow).toInt();
    m_shutDownCancelWindow = m_settings->value(
        "Alarms/ShutDownCancelWindow", m_shutDownCancelWindow).toInt();

    // ---- 定时参数 ----
    m_safetyCheckInterval = m_settings->value(
        "Alarms/SafetyCheckInterval", m_safetyCheckInterval).toInt();
    m_heartbeatInterval = m_settings->value(
        "Timing/HeartbeatInterval", m_heartbeatInterval).toInt();
    m_dataRefreshInterval = m_settings->value(
        "Timing/DataRefreshInterval", m_dataRefreshInterval).toInt();

    // 重建安全参数列表
    buildSafetyParams();

    qDebug() << "[ESU-Config] 加载完成: 节点=" << m_nodeName
             << "CAN0=" << m_can0Interface
             << "波特率=" << m_canBaudRate
             << "安全参数数=" << m_safetyParams.size();

    emit configChanged();
    return true;
}

// ============================================================
// 保存配置
// ============================================================

bool EsuConfig::save()
{
    qDebug() << "[ESU-Config] 保存配置到:" << m_settings->fileName();

    // ---- 节点标识 ----
    m_settings->setValue("Node/ID", static_cast<int>(m_nodeId));
    m_settings->setValue("Node/Name", m_nodeName);
    m_settings->setValue("Node/Type", m_nodeType);

    // ---- CAN 通信 ----
    m_settings->setValue("CAN/Interface0", m_can0Interface);
    m_settings->setValue("CAN/Interface1", m_can1Interface);
    m_settings->setValue("CAN/BaudRate", m_canBaudRate);

    // ---- 安全参数阈值 ----
    m_settings->setValue("Safety/LubeOilPressureLow", m_lubeOilPressureLow);
    m_settings->setValue("Safety/LubeOilPressureLowDelay", m_lubeOilPressureLowDelay);
    m_settings->setValue("Safety/CoolingWaterTempHigh", m_coolingWaterTempHigh);
    m_settings->setValue("Safety/CoolingWaterTempHighDelay", m_coolingWaterTempHighDelay);
    m_settings->setValue("Safety/OverspeedLimit", m_overspeedLimit);
    m_settings->setValue("Safety/OverspeedDelay", m_overspeedDelay);
    m_settings->setValue("Safety/ExhaustTempHigh", m_exhaustTempHigh);
    m_settings->setValue("Safety/ExhaustTempHighDelay", m_exhaustTempHighDelay);
    m_settings->setValue("Safety/OilMistDensityHigh", m_oilMistDensityHigh);
    m_settings->setValue("Safety/OilMistDensityHighDelay", m_oilMistDensityHighDelay);
    m_settings->setValue("Safety/ThrustBearingTempHigh", m_thrustBearingTempHigh);
    m_settings->setValue("Safety/ThrustBearingTempHighDelay", m_thrustBearingTempHighDelay);

    // ---- 报警参数 ----
    m_settings->setValue("Alarms/SlowDownCancelWindow", m_slowDownCancelWindow);
    m_settings->setValue("Alarms/ShutDownCancelWindow", m_shutDownCancelWindow);
    m_settings->setValue("Alarms/SafetyCheckInterval", m_safetyCheckInterval);

    // ---- 定时参数 ----
    m_settings->setValue("Timing/HeartbeatInterval", m_heartbeatInterval);
    m_settings->setValue("Timing/DataRefreshInterval", m_dataRefreshInterval);

    m_settings->sync();
    return true;
}

// ============================================================
// 构建安全参数列表
// ============================================================

void EsuConfig::buildSafetyParams()
{
    m_safetyParams.clear();

    // 滑油压力低 (SHUT_DOWN)
    m_safetyParams.append({
        SAFETY_LOBE_OIL_PRESSURE_LOW,
        QStringLiteral("滑油压力低"),
        ALARM_SHUT_DOWN,
        m_lubeOilPressureLow,
        m_lubeOilPressureLowDelay * 1000,  ///< 秒转毫秒
        true  ///< 可取消
    });

    // 冷却水温度高 (SLOW_DOWN)
    m_safetyParams.append({
        SAFETY_COOLING_WATER_TEMP_HIGH,
        QStringLiteral("冷却水温度高"),
        ALARM_SLOW_DOWN,
        m_coolingWaterTempHigh,
        m_coolingWaterTempHighDelay * 1000,
        true
    });

    // 超速 (SHUT_DOWN)
    m_safetyParams.append({
        SAFETY_OVERSPEED,
        QStringLiteral("超速"),
        ALARM_SHUT_DOWN,
        static_cast<double>(m_overspeedLimit),
        m_overspeedDelay * 1000,
        false  ///< 超速不可取消
    });

    // 排气温度高 (SLOW_DOWN)
    m_safetyParams.append({
        SAFETY_EXHAUST_TEMP_HIGH,
        QStringLiteral("排气温度高"),
        ALARM_SLOW_DOWN,
        m_exhaustTempHigh,
        m_exhaustTempHighDelay * 1000,
        true
    });

    // 油雾浓度高 (SHUT_DOWN)
    m_safetyParams.append({
        SAFETY_OIL_MIST_DENSITY_HIGH,
        QStringLiteral("油雾浓度高"),
        ALARM_SHUT_DOWN,
        m_oilMistDensityHigh,
        m_oilMistDensityHighDelay * 1000,
        false  ///< 油雾浓度高不可取消
    });

    // 推力轴承温度高 (SLOW_DOWN)
    m_safetyParams.append({
        SAFETY_THRUST_BEARING_TEMP,
        QStringLiteral("推力轴承温度高"),
        ALARM_SLOW_DOWN,
        m_thrustBearingTempHigh,
        m_thrustBearingTempHighDelay * 1000,
        true
    });
}
