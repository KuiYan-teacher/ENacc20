/*
 * @file safety_logic.h
 * @brief 安全保护逻辑
 *
 * 实现主机安全单元的核心安全保护逻辑
 * 包括:
 *   - 安全参数监测 (滑油压力、冷却水温度、超速、排气温度、油雾浓度、推力轴承温度)
 *   - 报警触发逻辑: 参数超限 -> 延时确认 -> 触发报警
 *   - 报警取消逻辑: SLOW_DOWN可取消(30秒窗口), SHUT_DOWN可取消
 *   - 报警状态管理: Inactive -> Active -> Acknowledged -> Inactive
 *
 * 对标 Kongsberg ACC20 系统的 Engine Safety Unit 安全逻辑
 */
#ifndef SAFETY_LOGIC_H
#define SAFETY_LOGIC_H

#include <QObject>
#include <QTimer>
#include <QMap>
#include <QElapsedTimer>

#include "can_protocol.h"
#include "esu_config.h"
#include "../io/safety_sensor.h"

// ============================================================
// 报警状态枚举
// ============================================================

/// 报警状态
enum AlarmState : uint8_t {
    ALARM_INACTIVE     = 0,  ///< 未激活
    ALARM_PENDING       = 1,  ///< 延时确认中 (参数超限但未超过延时)
    ALARM_ACTIVE        = 2,  ///< 已激活 (已确认超限)
    ALARM_ACKNOWLEDGED  = 3   ///< 已确认 (操作员已确认报警)
};

/// 报警状态名称 (中文)
inline QString alarmStateCN(AlarmState state)
{
    switch (state) {
    case ALARM_INACTIVE:     return QStringLiteral("未激活");
    case ALARM_PENDING:      return QStringLiteral("延时中");
    case ALARM_ACTIVE:       return QStringLiteral("已激活");
    case ALARM_ACKNOWLEDGED: return QStringLiteral("已确认");
    }
    return QStringLiteral("未知");
}

// ============================================================
// 单个安全参数报警条目
// ============================================================

/// 安全参数报警条目
struct SafetyAlarmEntry {
    SafetyParamConfig config;     ///< 参数配置
    AlarmState        state;      ///< 当前报警状态
    QElapsedTimer     pendingTimer;  ///< 延时计时器
    QElapsedTimer     activeTimer;   ///< 激活时间计时器 (用于取消窗口)
    double            currentValue;  ///< 当前实际值
    bool              cancelled;      ///< 是否已取消

    /// 构造函数
    explicit SafetyAlarmEntry(const SafetyParamConfig &cfg)
        : config(cfg)
        , state(ALARM_INACTIVE)
        , currentValue(0.0)
        , cancelled(false)
    {}
};

// ============================================================
// 安全逻辑类
// ============================================================

class SafetyLogic : public QObject {
    Q_OBJECT

public:
    /// 构造函数
    /// @param parent Qt 父对象
    explicit SafetyLogic(QObject *parent = nullptr);

    /// 析构函数
    ~SafetyLogic();

    // ===================== 初始化 =====================

    /// 从配置初始化安全参数
    void initialize(const EsuConfig *config);

    // ===================== 参数更新 =====================

    /// 更新滑油压力值
    void updateLubeOilPressure(double pressure);

    /// 更新冷却水温度值
    void updateCoolingWaterTemp(double temp);

    /// 更新超速状态 (转速值)
    void updateOverspeed(int rpm);

    /// 更新排气温度值
    void updateExhaustTemp(double temp);

    /// 更新油雾浓度值
    void updateOilMistDensity(double density);

    /// 更新推力轴承温度值
    void updateThrustBearingTemp(double temp);

    /// 使用传感器数据批量更新所有参数
    void updateFromSensorData(const SafetySensorData &data);

    // ===================== 报警操作 =====================

    /// 取消降速报警 (SLOW_DOWN)
    void cancelSlowDown();

    /// 取消停车报警 (SHUT_DOWN)
    void cancelShutDown();

    /// 立即触发并锁存紧急停车输出，不经过参数延时。
    void triggerEmergencyShutDown();

    /// 取消指定参数的报警
    /// @param paramId 参数ID
    void cancelAlarm(SafetyParamId paramId);

    /// 确认指定报警
    /// @param paramId 参数ID
    void acknowledgeAlarm(SafetyParamId paramId);

    /// 确认所有报警
    void acknowledgeAllAlarms();

    // ===================== 状态查询 =====================

    /// 是否有任何降速报警激活
    bool isSlowDownActive() const;

    /// 是否有任何停车报警激活
    bool isShutDownActive() const;

    /// 获取指定参数的报警状态
    AlarmState getAlarmState(SafetyParamId paramId) const;

    /// 获取所有报警条目
    QMap<SafetyParamId, SafetyAlarmEntry> alarmEntries() const { return m_alarms; }

    /// 获取激活的报警数量
    int activeAlarmCount() const;

signals:
    /// 报警触发信号
    /// @param paramId   参数ID
    /// @param alarmType 报警类型 (SLOW_DOWN/SHUT_DOWN)
    /// @param message   报警描述
    void alarmTriggered(SafetyParamId paramId, AlarmType alarmType,
                         const QString &message);

    /// 报警取消信号
    /// @param paramId 参数ID
    void alarmCancelled(SafetyParamId paramId);

    /// 报警状态变化信号
    /// @param paramId 参数ID
    /// @param newState 新状态
    void alarmStateChanged(SafetyParamId paramId, AlarmState newState);

    /// 降速命令信号 (发送到DGU/MEI)
    void slowDownCommand(bool active);

    /// 停车命令信号 (发送到DGU/MEI)
    void shutDownCommand(bool active);

private:
    // ===================== 内部方法 =====================

    /// 检查单个参数是否超限
    /// @param entry  报警条目
    /// @param value  当前值
    void checkParameter(SafetyAlarmEntry &entry, double value);

    /// 触发报警
    void triggerAlarm(SafetyAlarmEntry &entry);

    /// 清除报警 (参数恢复正常)
    void clearAlarm(SafetyAlarmEntry &entry);

    /// 发送报警数据到CAN总线
    void sendAlarmCanFrame(SafetyParamId paramId, AlarmType type,
                            AlarmState state, bool cancellable);

    // ===================== 成员变量 =====================

    QMap<SafetyParamId, SafetyAlarmEntry> m_alarms;  ///< 报警条目映射表

    int m_slowDownCancelWindow;  ///< 降速取消窗口 (秒)
    int m_shutDownCancelWindow; ///< 停车取消窗口 (秒)

    bool m_slowDownActive;      ///< 降速是否激活
    bool m_shutDownActive;      ///< 停车是否激活
};

#endif // SAFETY_LOGIC_H
