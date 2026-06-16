#ifndef ECR_ENGINE_DATA_H
#define ECR_ENGINE_DATA_H

#include <QObject>
#include <QDateTime>
#include <QList>
#include "enums.h"

/// 单个报警信息结构
struct AlarmInfo {
    int id;
    QString name;
    AlarmType type;
    bool active;
    bool acknowledged;
    QDateTime timestamp;
    QString description;

    bool canCancel() const {
        return type == ALARM_SLOW_DOWN;
    }
};

/// 主机数据模型
/// 统一管理所有实时状态数据，通过信号通知UI更新
/// 集控室DPU与驾驶台ACP共用相同的数据模型设计
class EngineDataModel : public QObject {
    Q_OBJECT

public:
    explicit EngineDataModel(QObject *parent = nullptr);

    // ===================== 转速相关 =====================
    int currentRpm() const { return m_currentRpm; }
    int setpointRpm() const { return m_setpointRpm; }
    int leverPosition() const { return m_leverPosition; }
    int startAirPressure() const { return m_startAirPressure; }
    int fuelIndex() const { return m_fuelIndex; }

    void setCurrentRpm(int rpm);
    void setSetpointRpm(int rpm);
    void setLeverPosition(int pos);
    void setStartAirPressure(int bar);
    void setFuelIndex(int percent);

    // ===================== 控制位置 =====================
    ControlPosition currentControl() const { return m_currentControl; }
    void setCurrentControl(ControlPosition pos);

    // ===================== 辅车钟 =====================
    AuxTelegraphState auxState() const { return m_auxState; }
    void setAuxState(AuxTelegraphState state);

    // ===================== 车钟挡位 =====================
    TelegraphGear currentGear() const { return m_currentGear; }
    TelegraphGear previousGear() const { return m_prevGear; }
    void setCurrentGear(TelegraphGear g);

    // ===================== 系统状态 =====================
    SystemFlags systemFlags() const { return m_flags; }
    void setSystemFlags(const SystemFlags &flags);

    // 单个标志修改
    void setEngineReady(bool v);
    void setSystemReady(bool v);
    void setAtSea(bool v);
    void setEmergencyStop(bool v);
    void setSlowDownActive(bool v);
    void setShutDownActive(bool v);
    void setStartLocked(bool v);
    void setWrongWay(bool v);

    // ===================== 报警管理 =====================
    QList<AlarmInfo> activeAlarms() const;
    QList<AlarmInfo> allAlarms() const;
    void addAlarm(int id, const QString &name, AlarmType type, const QString &desc = "");
    void updateAlarm(int id, bool active);
    void acknowledgeAlarm(int id);
    void clearAlarm(int id);
    int activeAlarmCount() const;
    bool hasUnacknowledgedAlarms() const;

    // ===================== 限制参数 =====================
    int minRpmLimit() const { return m_minRpm; }
    int maxRpmLimit() const { return m_maxRpm; }
    int criticalRpmLow() const { return m_criticalLow; }
    int criticalRpmHigh() const { return m_criticalHigh; }
    void setMinRpmLimit(int rpm);
    void setMaxRpmLimit(int rpm);
    void setCriticalRpmRange(int low, int high);

signals:
    // 数据更新信号，UI监听这些信号进行更新
    void rpmChanged(int current, int setpoint);
    void leverPositionChanged(int pos);
    void fuelIndexChanged(int idx);
    void airPressureChanged(int bar);
    void controlPositionChanged(ControlPosition pos);
    void auxStateChanged(AuxTelegraphState state);
    void gearChanged(TelegraphGear gear);
    void alarmListChanged();
    void systemFlagsChanged();
    void rpmLimitsChanged();

private:
    // 转速数据
    int m_currentRpm;       ///< 实际转速
    int m_setpointRpm;      ///< 设定转速（SETP）
    int m_leverPosition;    ///< 手柄/按钮位置
    int m_startAirPressure; ///< 起动空气压力 (bar)
    int m_fuelIndex;        ///< 燃油指数 (%)

    // 控制位置
    ControlPosition m_currentControl;

    // 辅车钟
    AuxTelegraphState m_auxState;

    // 车钟挡位
    TelegraphGear m_currentGear;
    TelegraphGear m_prevGear;

    // 系统标志
    SystemFlags m_flags;

    // 报警列表
    QList<AlarmInfo> m_alarms;

    // 限制参数
    int m_minRpm;
    int m_maxRpm;
    int m_criticalLow;
    int m_criticalHigh;
};

#endif // ECR_ENGINE_DATA_H
