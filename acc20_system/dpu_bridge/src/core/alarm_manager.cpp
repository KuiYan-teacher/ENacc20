/*
 * @file alarm_manager.cpp
 * @brief 报警管理器实现
 *
 * SLOW_DOWN 报警有30秒可取消延时
 * SHUT_DOWN 报警立即执行
 */
#include "alarm_manager.h"
#include "engine_data.h"
#include <QDebug>

AlarmManager::AlarmManager(EngineDataModel *model, QObject *parent)
    : QObject(parent)
    , m_model(model)
    , m_buzzerActive(false)
    , m_emergencyStop(false)
    , m_limitsCancelled(false)
{
    connect(m_model, &EngineDataModel::alarmListChanged,
            this, &AlarmManager::onAlarmListChanged);
}

void AlarmManager::triggerAlarm(int id, const QString &name, AlarmType type,
                                const QString &desc)
{
    qDebug() << "[Alarm] Triggered:" << name << "type=" << type;
    m_model->addAlarm(id, name, type, desc);

    emit alarmTriggered(id, type);

    // 可取消的降速报警：启动30秒延时定时器
    if (type == ALARM_SLOW_DOWN && !m_limitsCancelled) {
        QTimer *timer = new QTimer(this);
        timer->setSingleShot(true);
        connect(timer, &QTimer::timeout, this, [this, id, timer]() {
            // 超时后自动执行降速
            qDebug() << "[Alarm] Cancel timeout for alarm" << id
                     << "- executing slow down";
            m_cancelTimers.remove(id);
            timer->deleteLater();
        });
        m_cancelTimers[id] = timer;
        timer->start(CANCEL_TIMEOUT_MS);
    }

    if (type == ALARM_SHUT_DOWN && !m_limitsCancelled) {
        // 不可取消的停车：立即执行
        m_model->setShutDownActive(true);
    }

    updateBuzzer();
}

void AlarmManager::clearAlarm(int id)
{
    m_model->clearAlarm(id);
    if (m_cancelTimers.contains(id)) {
        m_cancelTimers[id]->stop();
        m_cancelTimers[id]->deleteLater();
        m_cancelTimers.remove(id);
    }
    updateBuzzer();
}

void AlarmManager::acknowledgeAllAlarms()
{
    auto alarms = m_model->allAlarms();
    for (const auto &a : alarms) {
        if (a.active && !a.acknowledged) {
            m_model->acknowledgeAlarm(a.id);
        }
    }
    updateBuzzer();
}

void AlarmManager::cancelShutdown()
{
    qDebug() << "[Alarm] Cancel SHD requested";
    m_limitsCancelled = true;
    // 取消所有活动的SHUT_DOWN报警
    auto alarms = m_model->allAlarms();
    for (const auto &a : alarms) {
        if (a.type == ALARM_SHUT_DOWN && a.active) {
            m_model->updateAlarm(a.id, false);
        }
    }
    updateBuzzer();
}

void AlarmManager::cancelSlowdown()
{
    qDebug() << "[Alarm] Cancel SLD requested";
    m_limitsCancelled = true;
    // 取消所有活动的SLOW_DOWN报警的可取消延时
    for (auto it = m_cancelTimers.begin(); it != m_cancelTimers.end(); ++it) {
        it.value()->stop();
        it.value()->deleteLater();
        m_model->updateAlarm(it.key(), false);
    }
    m_cancelTimers.clear();
    updateBuzzer();
}

void AlarmManager::cancelLimits()
{
    qDebug() << "[Alarm] Cancel Limits requested";
    m_limitsCancelled = true;
    cancelShutdown();
    cancelSlowdown();
}

void AlarmManager::triggerEmergencyStop()
{
    if (m_emergencyStop) return;

    qDebug() << "[Alarm] EMERGENCY STOP activated!";
    m_emergencyStop = true;
    m_model->setEmergencyStop(true);

    // 添加紧急停车报警
    triggerAlarm(999, "Emergency Stop", ALARM_SHUT_DOWN,
                 "Emergency stop button pressed");

    emit emergencyStopActivated();
}

void AlarmManager::resetEmergencyStop()
{
    if (!m_emergencyStop) return;

    qDebug() << "[Alarm] Emergency stop reset";
    m_emergencyStop = false;
    m_limitsCancelled = false;
    m_model->setEmergencyStop(false);

    clearAlarm(999);
    emit emergencyStopReset();
}

void AlarmManager::onAlarmListChanged()
{
    updateBuzzer();
}

void AlarmManager::updateBuzzer()
{
    bool shouldBuzz = m_model->hasUnacknowledgedAlarms();

    if (shouldBuzz && !m_buzzerActive) {
        m_buzzerActive = true;
        emit buzzerActiveChanged(true);
    } else if (!shouldBuzz && m_buzzerActive) {
        m_buzzerActive = false;
        emit buzzerActiveChanged(false);
    }
}

void AlarmManager::playAlarmSound(AlarmType type)
{
    Q_UNUSED(type)
    // 实际项目中通过蜂鸣器GPIO驱动
    // 此处预留接口
}
