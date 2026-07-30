/*
 * @file safety_logic.cpp
 * @brief 安全保护逻辑实现
 *
 * 实现主机安全单元的核心安全保护逻辑
 * 参数超限 -> 延时确认 -> 触发报警
 * 报警状态管理: Inactive -> Pending -> Active -> Acknowledged -> Inactive
 */
#include "safety_logic.h"
#include "can_protocol.h"

#include <QDebug>
#include <cmath>

// ============================================================
// 构造/析构
// ============================================================

SafetyLogic::SafetyLogic(QObject *parent)
    : QObject(parent)
    , m_slowDownCancelWindow(30)
    , m_shutDownCancelWindow(30)
    , m_slowDownActive(false)
    , m_shutDownActive(false)
{
}

SafetyLogic::~SafetyLogic()
{
}

// ============================================================
// 初始化
// ============================================================

void SafetyLogic::initialize(const EsuConfig *config)
{
    if (!config) {
        qWarning() << "[SafetyLogic] 配置为空, 无法初始化";
        return;
    }

    qDebug() << "[SafetyLogic] 初始化安全保护逻辑...";

    // 清空现有报警条目
    m_alarms.clear();

    // 加载取消窗口
    m_slowDownCancelWindow = config->slowDownCancelWindow();
    m_shutDownCancelWindow = config->shutDownCancelWindow();

    // 从配置创建报警条目
    for (const SafetyParamConfig &param : config->safetyParams()) {
        m_alarms.insert(param.id, SafetyAlarmEntry(param));
        qDebug() << "[SafetyLogic] 注册安全参数:"
                 << param.name
                 << "阈值:" << param.threshold
                 << "延时:" << param.delayMs << "ms"
                 << "等级:" << (param.alarmType == ALARM_SLOW_DOWN ? "SLOW_DOWN" : "SHUT_DOWN")
                 << "可取消:" << (param.cancellable ? "是" : "否");
    }

    // 重置状态
    m_slowDownActive = false;
    m_shutDownActive = false;

    qDebug() << "[SafetyLogic] 初始化完成, 共注册"
             << m_alarms.size() << "个安全参数";
}

// ============================================================
// 参数更新
// ============================================================

void SafetyLogic::updateLubeOilPressure(double pressure)
{
    auto it = m_alarms.find(SAFETY_LOBE_OIL_PRESSURE_LOW);
    if (it != m_alarms.end()) {
        it->currentValue = pressure;
        checkParameter(it.value(), pressure);
    }
}

void SafetyLogic::updateCoolingWaterTemp(double temp)
{
    auto it = m_alarms.find(SAFETY_COOLING_WATER_TEMP_HIGH);
    if (it != m_alarms.end()) {
        it->currentValue = temp;
        checkParameter(it.value(), temp);
    }
}

void SafetyLogic::updateOverspeed(int rpm)
{
    auto it = m_alarms.find(SAFETY_OVERSPEED);
    if (it != m_alarms.end()) {
        it->currentValue = static_cast<double>(rpm);
        checkParameter(it.value(), static_cast<double>(rpm));
    }
}

void SafetyLogic::updateExhaustTemp(double temp)
{
    auto it = m_alarms.find(SAFETY_EXHAUST_TEMP_HIGH);
    if (it != m_alarms.end()) {
        it->currentValue = temp;
        checkParameter(it.value(), temp);
    }
}

void SafetyLogic::updateOilMistDensity(double density)
{
    auto it = m_alarms.find(SAFETY_OIL_MIST_DENSITY_HIGH);
    if (it != m_alarms.end()) {
        it->currentValue = density;
        checkParameter(it.value(), density);
    }
}

void SafetyLogic::updateThrustBearingTemp(double temp)
{
    auto it = m_alarms.find(SAFETY_THRUST_BEARING_TEMP);
    if (it != m_alarms.end()) {
        it->currentValue = temp;
        checkParameter(it.value(), temp);
    }
}

void SafetyLogic::updateFromSensorData(const SafetySensorData &data)
{
    if (!data.sensorValid) {
        qWarning() << "[SafetyLogic] 传感器数据无效, 跳过检查";
        return;
    }

    // 逐项更新并检查
    updateLubeOilPressure(data.lubeOilPressure);
    updateCoolingWaterTemp(data.coolingWaterTemp);
    updateOverspeed(data.overspeedSwitch ? 999 : 0);  ///< 超速开关为布尔量
    updateExhaustTemp(data.exhaustTemp);
    updateOilMistDensity(data.oilMistDensity);
    updateThrustBearingTemp(data.thrustBearingTemp);
}

// ============================================================
// 报警操作
// ============================================================

void SafetyLogic::cancelSlowDown()
{
    qDebug() << "[SafetyLogic] 收到取消降速命令";

    bool anyCancelled = false;
    for (auto it = m_alarms.begin(); it != m_alarms.end(); ++it) {
        if (it->config.alarmType == ALARM_SLOW_DOWN
            && it->config.cancellable
            && (it->state == ALARM_ACTIVE || it->state == ALARM_ACKNOWLEDGED)) {
            it->cancelled = true;
            clearAlarm(it.value());
            anyCancelled = true;
            qDebug() << "[SafetyLogic] 取消降速:" << it->config.name;
        }
    }

    if (anyCancelled) {
        m_slowDownActive = false;
        emit slowDownCommand(false);
    }
}

void SafetyLogic::cancelShutDown()
{
    qDebug() << "[SafetyLogic] 收到取消停车命令";

    bool anyCancelled = false;
    for (auto it = m_alarms.begin(); it != m_alarms.end(); ++it) {
        if (it->config.alarmType == ALARM_SHUT_DOWN
            && it->config.cancellable
            && (it->state == ALARM_ACTIVE || it->state == ALARM_ACKNOWLEDGED)) {
            it->cancelled = true;
            clearAlarm(it.value());
            anyCancelled = true;
            qDebug() << "[SafetyLogic] 取消停车:" << it->config.name;
        }
    }

    if (anyCancelled) {
        m_shutDownActive = false;
        emit shutDownCommand(false);
    }
}

void SafetyLogic::triggerEmergencyShutDown()
{
    if (!m_shutDownActive) {
        m_shutDownActive = true;
        qCritical() << "[SafetyLogic] 紧急停车已触发";
    }
    emit shutDownCommand(true);
}

void SafetyLogic::cancelAlarm(SafetyParamId paramId)
{
    auto it = m_alarms.find(paramId);
    if (it != m_alarms.end() && it->config.cancellable) {
        it->cancelled = true;
        clearAlarm(it.value());
    }
}

void SafetyLogic::acknowledgeAlarm(SafetyParamId paramId)
{
    auto it = m_alarms.find(paramId);
    if (it != m_alarms.end() && it->state == ALARM_ACTIVE) {
        it->state = ALARM_ACKNOWLEDGED;
        qDebug() << "[SafetyLogic] 确认报警:" << it->config.name;
        emit alarmStateChanged(paramId, ALARM_ACKNOWLEDGED);
    }
}

void SafetyLogic::acknowledgeAllAlarms()
{
    for (auto it = m_alarms.begin(); it != m_alarms.end(); ++it) {
        if (it->state == ALARM_ACTIVE) {
            it->state = ALARM_ACKNOWLEDGED;
            emit alarmStateChanged(it.key(), ALARM_ACKNOWLEDGED);
        }
    }
    qDebug() << "[SafetyLogic] 确认所有报警";
}

// ============================================================
// 状态查询
// ============================================================

bool SafetyLogic::isSlowDownActive() const
{
    return m_slowDownActive;
}

bool SafetyLogic::isShutDownActive() const
{
    return m_shutDownActive;
}

AlarmState SafetyLogic::getAlarmState(SafetyParamId paramId) const
{
    auto it = m_alarms.find(paramId);
    if (it != m_alarms.end()) {
        return it->state;
    }
    return ALARM_INACTIVE;
}

int SafetyLogic::activeAlarmCount() const
{
    int count = 0;
    for (auto it = m_alarms.constBegin(); it != m_alarms.constEnd(); ++it) {
        if (it->state == ALARM_ACTIVE || it->state == ALARM_ACKNOWLEDGED) {
            count++;
        }
    }
    return count;
}

// ============================================================
// 内部方法: 参数检查
// ============================================================

void SafetyLogic::checkParameter(SafetyAlarmEntry &entry, double value)
{
    // 如果已取消, 不再检查
    if (entry.cancelled) {
        return;
    }

    bool exceeded = false;

    // 判断是否超限
    // 滑油压力: 低于阈值为超限
    if (entry.config.id == SAFETY_LOBE_OIL_PRESSURE_LOW) {
        exceeded = (value < entry.config.threshold);
    }
    // 超速: 超过阈值为超限 (使用开关量时, true=超限)
    else if (entry.config.id == SAFETY_OVERSPEED) {
        exceeded = (value > entry.config.threshold);
    }
    // 其他参数: 超过阈值为超限
    else {
        exceeded = (value > entry.config.threshold);
    }

    if (exceeded) {
        // ---- 参数超限 ----
        switch (entry.state) {
        case ALARM_INACTIVE:
            // 开始延时确认
            entry.state = ALARM_PENDING;
            entry.pendingTimer.start();
            qDebug() << "[SafetyLogic]" << entry.config.name
                     << "超限! 值:" << value
                     << "阈值:" << entry.config.threshold
                     << "开始延时" << entry.config.delayMs << "ms";
            emit alarmStateChanged(entry.config.id, ALARM_PENDING);
            break;

        case ALARM_PENDING:
            // 检查延时是否已到
            if (entry.pendingTimer.elapsed() >= entry.config.delayMs) {
                triggerAlarm(entry);
            }
            break;

        case ALARM_ACTIVE:
        case ALARM_ACKNOWLEDGED:
            // 报警已激活, 保持状态
            break;
        }
    } else {
        // ---- 参数恢复正常 ----
        if (entry.state == ALARM_PENDING) {
            // 延时期间恢复正常, 取消报警
            entry.state = ALARM_INACTIVE;
            entry.pendingTimer.invalidate();
            qDebug() << "[SafetyLogic]" << entry.config.name
                     << "恢复正常, 取消延时";
            emit alarmStateChanged(entry.config.id, ALARM_INACTIVE);
        } else if (entry.state == ALARM_ACTIVE || entry.state == ALARM_ACKNOWLEDGED) {
            // 参数恢复正常, 清除报警
            clearAlarm(entry);
        }
    }
}

// ============================================================
// 内部方法: 触发报警
// ============================================================

void SafetyLogic::triggerAlarm(SafetyAlarmEntry &entry)
{
    entry.state = ALARM_ACTIVE;
    entry.activeTimer.start();
    entry.cancelled = false;

    QString msg = QString("%1: 当前值=%2, 阈值=%3")
                      .arg(entry.config.name)
                      .arg(entry.currentValue, 0, 'f', 1)
                      .arg(entry.config.threshold, 0, 'f', 1);

    qDebug() << "[SafetyLogic] *** 报警触发 ***" << msg
             << "等级:" << alarmTypeCN(entry.config.alarmType);

    // 发送报警信号
    emit alarmTriggered(entry.config.id, entry.config.alarmType, msg);

    // 发送报警CAN帧
    sendAlarmCanFrame(entry.config.id, entry.config.alarmType,
                      ALARM_ACTIVE, entry.config.cancellable);

    // 更新全局降速/停车状态
    if (entry.config.alarmType == ALARM_SLOW_DOWN) {
        m_slowDownActive = true;
        emit slowDownCommand(true);
    } else if (entry.config.alarmType == ALARM_SHUT_DOWN) {
        m_shutDownActive = true;
        emit shutDownCommand(true);
    }

    emit alarmStateChanged(entry.config.id, ALARM_ACTIVE);
}

// ============================================================
// 内部方法: 清除报警
// ============================================================

void SafetyLogic::clearAlarm(SafetyAlarmEntry &entry)
{
    AlarmState oldState = entry.state;
    entry.state = ALARM_INACTIVE;
    entry.pendingTimer.invalidate();
    entry.activeTimer.invalidate();
    entry.cancelled = false;

    if (oldState != ALARM_INACTIVE) {
        qDebug() << "[SafetyLogic]" << entry.config.name
                 << "报警清除 (" << alarmStateCN(oldState) << " -> 未激活)";

        // 发送报警取消CAN帧
        sendAlarmCanFrame(entry.config.id, entry.config.alarmType,
                          ALARM_INACTIVE, entry.config.cancellable);

        emit alarmCancelled(entry.config.id);
        emit alarmStateChanged(entry.config.id, ALARM_INACTIVE);
    }

    // 重新检查全局降速/停车状态
    m_slowDownActive = false;
    m_shutDownActive = false;
    for (auto it = m_alarms.constBegin(); it != m_alarms.constEnd(); ++it) {
        if (it->state == ALARM_ACTIVE || it->state == ALARM_ACKNOWLEDGED) {
            if (it->config.alarmType == ALARM_SLOW_DOWN) {
                m_slowDownActive = true;
            } else if (it->config.alarmType == ALARM_SHUT_DOWN) {
                m_shutDownActive = true;
            }
        }
    }

    // 更新命令信号
    emit slowDownCommand(m_slowDownActive);
    emit shutDownCommand(m_shutDownActive);
}

// ============================================================
// 内部方法: 发送报警CAN帧
// ============================================================

void SafetyLogic::sendAlarmCanFrame(SafetyParamId paramId, AlarmType type,
                                      AlarmState state, bool cancellable)
{
    // 构造报警数据消息
    CanMsgAlarm alarmMsg;
    std::memset(&alarmMsg, 0, sizeof(alarmMsg));
    alarmMsg.alarmId = static_cast<uint16_t>(paramId);
    alarmMsg.alarmType = static_cast<uint8_t>(type);
    alarmMsg.alarmState = static_cast<uint8_t>(state);
    alarmMsg.cancellable = cancellable ? 1 : 0;

    // 注意: 实际发送由 EsuController 通过 DpuBase::sendCanFrame 完成
    // 此处仅构造数据, 通过信号通知控制器
    QByteArray data(reinterpret_cast<const char*>(&alarmMsg), sizeof(alarmMsg));

    qDebug() << "[SafetyLogic] 报警CAN帧: ID=0x"
             << QString::number(static_cast<uint16_t>(paramId), 16)
             << "类型:" << alarmTypeCN(type)
             << "状态:" << alarmStateCN(state);
}
