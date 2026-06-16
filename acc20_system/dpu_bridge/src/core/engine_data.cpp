/*
 * @file engine_data.cpp
 * @brief 主机数据模型实现
 *
 * 所有setter带脏检查，值变化时emit对应信号
 */
#include "engine_data.h"
#include <algorithm>

EngineDataModel::EngineDataModel(QObject *parent)
    : QObject(parent)
    , m_currentRpm(0)
    , m_setpointRpm(0)
    , m_leverPosition(0)
    , m_startAirPressure(30)
    , m_fuelIndex(0)
    , m_currentControl(CONTROL_LOCAL)
    , m_auxState(AUX_NAV)
    , m_currentGear(TG_STOP)
    , m_prevGear(TG_STOP)
    , m_flags(createEmptySystemFlags())
    , m_minRpm(-120)
    , m_maxRpm(120)
    , m_criticalLow(40)
    , m_criticalHigh(60)
{
}

void EngineDataModel::setCurrentRpm(int rpm)
{
    if (m_currentRpm != rpm) {
        m_currentRpm = rpm;
        emit rpmChanged(m_currentRpm, m_setpointRpm);
    }
}

void EngineDataModel::setSetpointRpm(int rpm)
{
    if (m_setpointRpm != rpm) {
        m_setpointRpm = rpm;
        emit rpmChanged(m_currentRpm, m_setpointRpm);
    }
}

void EngineDataModel::setLeverPosition(int pos)
{
    if (m_leverPosition != pos) {
        m_leverPosition = pos;
        emit leverPositionChanged(pos);

        // 同步更新车钟挡位
        TelegraphGear newGear = valueToGear(pos, m_currentGear);
        if (newGear != m_currentGear) {
            setCurrentGear(newGear);
        }
    }
}

void EngineDataModel::setStartAirPressure(int bar)
{
    if (m_startAirPressure != bar) {
        m_startAirPressure = bar;
        emit airPressureChanged(bar);
    }
}

void EngineDataModel::setFuelIndex(int percent)
{
    percent = qBound(0, percent, 100);
    if (m_fuelIndex != percent) {
        m_fuelIndex = percent;
        emit fuelIndexChanged(percent);
    }
}

void EngineDataModel::setCurrentControl(ControlPosition pos)
{
    if (m_currentControl != pos) {
        m_currentControl = pos;
        emit controlPositionChanged(pos);
    }
}

void EngineDataModel::setAuxState(AuxTelegraphState state)
{
    if (m_auxState != state) {
        m_auxState = state;
        emit auxStateChanged(state);
    }
}

void EngineDataModel::setCurrentGear(TelegraphGear g)
{
    if (m_currentGear != g) {
        m_prevGear = m_currentGear;
        m_currentGear = g;
        emit gearChanged(g);
    }
}

void EngineDataModel::setSystemFlags(const SystemFlags &flags)
{
    m_flags = flags;
    emit systemFlagsChanged();
}

void EngineDataModel::setEngineReady(bool v)
{
    if (m_flags.engineReady != v) {
        m_flags.engineReady = v;
        emit systemFlagsChanged();
    }
}

void EngineDataModel::setSystemReady(bool v)
{
    if (m_flags.systemReady != v) {
        m_flags.systemReady = v;
        emit systemFlagsChanged();
    }
}

void EngineDataModel::setAtSea(bool v)
{
    if (m_flags.atSea != v) {
        m_flags.atSea = v;
        emit systemFlagsChanged();
    }
}

void EngineDataModel::setEmergencyStop(bool v)
{
    if (m_flags.emergencyStop != v) {
        m_flags.emergencyStop = v;
        emit systemFlagsChanged();
    }
}

void EngineDataModel::setSlowDownActive(bool v)
{
    if (m_flags.slowDownActive != v) {
        m_flags.slowDownActive = v;
        emit systemFlagsChanged();
    }
}

void EngineDataModel::setShutDownActive(bool v)
{
    if (m_flags.shutDownActive != v) {
        m_flags.shutDownActive = v;
        emit systemFlagsChanged();
    }
}

void EngineDataModel::setStartLocked(bool v)
{
    if (m_flags.startLocked != v) {
        m_flags.startLocked = v;
        emit systemFlagsChanged();
    }
}

void EngineDataModel::setWrongWay(bool v)
{
    if (m_flags.wrongWay != v) {
        m_flags.wrongWay = v;
        emit systemFlagsChanged();
    }
}

QList<AlarmInfo> EngineDataModel::activeAlarms() const
{
    QList<AlarmInfo> result;
    for (const auto &a : m_alarms) {
        if (a.active) {
            result.append(a);
        }
    }
    return result;
}

QList<AlarmInfo> EngineDataModel::allAlarms() const
{
    return m_alarms;
}

void EngineDataModel::addAlarm(int id, const QString &name, AlarmType type, const QString &desc)
{
    AlarmInfo info;
    info.id = id;
    info.name = name;
    info.type = type;
    info.active = true;
    info.acknowledged = false;
    info.timestamp = QDateTime::currentDateTime();
    info.description = desc;

    // 检查是否已存在同ID报警
    for (auto &existing : m_alarms) {
        if (existing.id == id) {
            existing.active = true;
            existing.timestamp = QDateTime::currentDateTime();
            emit alarmListChanged();
            return;
        }
    }
    m_alarms.append(info);
    emit alarmListChanged();
}

void EngineDataModel::updateAlarm(int id, bool active)
{
    for (auto &a : m_alarms) {
        if (a.id == id && a.active != active) {
            a.active = active;
            emit alarmListChanged();
            return;
        }
    }
}

void EngineDataModel::acknowledgeAlarm(int id)
{
    for (auto &a : m_alarms) {
        if (a.id == id && !a.acknowledged) {
            a.acknowledged = true;
            emit alarmListChanged();
            return;
        }
    }
}

void EngineDataModel::clearAlarm(int id)
{
    auto it = std::remove_if(m_alarms.begin(), m_alarms.end(),
                           [id](const AlarmInfo &a) { return a.id == id; });
    if (it != m_alarms.end()) {
        m_alarms.erase(it, m_alarms.end());
        emit alarmListChanged();
    }
}

int EngineDataModel::activeAlarmCount() const
{
    int count = 0;
    for (const auto &a : m_alarms) {
        if (a.active) count++;
    }
    return count;
}

bool EngineDataModel::hasUnacknowledgedAlarms() const
{
    for (const auto &a : m_alarms) {
        if (a.active && !a.acknowledged) {
            return true;
        }
    }
    return false;
}

void EngineDataModel::setMinRpmLimit(int rpm)
{
    if (m_minRpm != rpm) {
        m_minRpm = rpm;
        emit rpmLimitsChanged();
    }
}

void EngineDataModel::setMaxRpmLimit(int rpm)
{
    if (m_maxRpm != rpm) {
        m_maxRpm = rpm;
        emit rpmLimitsChanged();
    }
}

void EngineDataModel::setCriticalRpmRange(int low, int high)
{
    m_criticalLow = low;
    m_criticalHigh = high;
    emit rpmLimitsChanged();
}
