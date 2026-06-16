/*
 * @file alarm_manager.h
 * @brief 报警管理器
 *
 * 管理所有报警的触发、取消、确认逻辑
 * triggerAlarm(), cancelSlowdown(), cancelShutdown()
 * SLOW_DOWN 30秒可取消延时
 */
#ifndef ALARM_MANAGER_H
#define ALARM_MANAGER_H

#include <QObject>
#include <QTimer>
#include <QMap>
#include "engine_data.h"

class EngineDataModel;

/// 报警管理器
/// 管理所有报警的触发、取消、确认逻辑
class AlarmManager : public QObject {
    Q_OBJECT

public:
    explicit AlarmManager(EngineDataModel *model, QObject *parent = nullptr);

    /// 触发报警
    void triggerAlarm(int id, const QString &name, AlarmType type,
                      const QString &desc = "");

    /// 清除报警
    void clearAlarm(int id);

    /// 确认报警
    void acknowledgeAllAlarms();

    /// 取消可取消的降速/停车
    void cancelShutdown();
    void cancelSlowdown();
    void cancelLimits();

    /// 触发紧急停车
    void triggerEmergencyStop();

    /// 复位紧急停车
    void resetEmergencyStop();

    /// 是否有蜂鸣器
    bool isBuzzerActive() const { return m_buzzerActive; }

signals:
    /// 蜂鸣器状态变化
    void buzzerActiveChanged(bool active);

    /// 报警触发
    void alarmTriggered(int id, AlarmType type);

    /// 紧急停车触发
    void emergencyStopActivated();

    /// 紧急停车复位
    void emergencyStopReset();

private slots:
    void onAlarmListChanged();

private:
    void updateBuzzer();
    void playAlarmSound(AlarmType type);

    EngineDataModel *m_model;
    bool m_buzzerActive;
    bool m_emergencyStop;
    bool m_limitsCancelled;

    // 报警延时定时器（可取消期）
    QMap<int, QTimer*> m_cancelTimers;
    static constexpr int CANCEL_TIMEOUT_MS = 30000;  ///< 可取消期30秒
};

#endif // ALARM_MANAGER_H
