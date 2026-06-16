#ifndef ACC20_ENGINE_LOGIC_H
#define ACC20_ENGINE_LOGIC_H

#include <QObject>
#include <QTimer>

// ============================================================
// ACC20 主机接口DPU — 主机遥控逻辑
// 实现主机起动/停车/换向状态机
//
// 主机运行状态机:
//   STOPPED -> STARTING -> RUNNING -> STOPPING -> STOPPED
//
// 换向逻辑:
//   AHEAD -> REVERSING -> ASTERN
//   ASTERN -> REVERSING -> AHEAD
//
// 起动保护:
//   - 起动条件检查 (起动空气压力、盘车机、滑油压力等)
//   - 起动超时保护 (默认30秒)
//   - 连续起动限制 (默认3次)
// ============================================================

/// 主机运行状态枚举
enum EngineRunState : uint8_t {
    ENGINE_STOPPED   = 0,  ///< 停车状态
    ENGINE_STARTING  = 1,  ///< 起动中
    ENGINE_RUNNING   = 2,  ///< 运转中
    ENGINE_STOPPING  = 3   ///< 停车中
};

/// 主机方向状态枚举
enum EngineDirection : uint8_t {
    DIR_STOP   = 0,  ///< 停车 (无方向)
    DIR_AHEAD  = 1,  ///< 正车
    DIR_ASTERN = 2   ///< 倒车
};

/// 起动失败原因枚举
enum StartFailReason : uint8_t {
    START_FAIL_NONE           = 0,  ///< 无失败
    START_FAIL_LOW_AIR         = 1,  ///< 起动空气压力不足
    START_FAIL_TURNING_GEAR    = 2,  ///< 盘车机未脱开
    START_FAIL_LOW_LUBE_OIL    = 3,  ///< 滑油压力低
    START_FAIL_TIMEOUT         = 4,  ///< 起动超时
    START_FAIL_MAX_ATTEMPTS    = 5,  ///< 超过最大起动次数
    START_FAIL_OVERSPEED       = 6   ///< 超速保护
};

class EngineLogic : public QObject {
    Q_OBJECT

public:
    /// 构造函数
    /// @param parent Qt 父对象
    explicit EngineLogic(QObject *parent = nullptr);

    // ===================== 状态查询 =====================

    /// 获取当前运行状态
    EngineRunState runState() const { return m_runState; }

    /// 获取当前方向
    EngineDirection direction() const { return m_direction; }

    /// 主机是否正在运转
    bool isRunning() const { return m_runState == ENGINE_RUNNING; }

    /// 主机是否正在起动
    bool isStarting() const { return m_runState == ENGINE_STARTING; }

    /// 主机是否正在换向
    bool isReversing() const { return m_reversingActive; }

    /// 获取连续起动计数
    int startAttemptCount() const { return m_startAttemptCount; }

    /// 获取起动失败原因
    StartFailReason lastFailReason() const { return m_lastFailReason; }

    // ===================== 控制命令 =====================

    /// 请求起动主机
    /// @return true=接受命令, false=拒绝 (条件不满足)
    bool requestStart();

    /// 请求停车
    void requestStop();

    /// 请求换向
    /// @param targetDirection 目标方向 (DIR_AHEAD 或 DIR_ASTERN)
    /// @return true=接受命令, false=拒绝
    bool requestReverse(EngineDirection targetDirection);

    /// 紧急停车
    void emergencyStop();

    /// 复位 (清除故障/报警, 重置起动计数)
    void reset();

    // ===================== 传感器数据更新 =====================

    /// 更新传感器数据 (由 MeiController 周期调用)
    /// @param startAirPressure 起动空气压力 (bar)
    /// @param lubeOilPressure  滑油压力 (bar)
    /// @param turningGearOff  盘车机是否脱开
    /// @param overspeed        是否超速
    /// @param engineRunning    主机是否运转
    /// @param actualRpm        实际转速 (rpm)
    void updateSensorData(float startAirPressure, float lubeOilPressure,
                          bool turningGearOff, bool overspeed,
                          bool engineRunning, int actualRpm);

    // ===================== 参数设置 =====================

    void setStartTimeout(int seconds) { m_startTimeoutSec = seconds; }
    void setMaxStartAttempts(int count) { m_maxStartAttempts = count; }
    void setStartAirPressureThreshold(float bar) { m_startAirPressureThreshold = bar; }
    void setReversingTimeout(int seconds) { m_reversingTimeoutSec = seconds; }
    void setRunningRpmThreshold(int rpm) { m_runningRpmThreshold = rpm; }

signals:
    /// 运行状态变化信号
    /// @param newState 新状态
    void runStateChanged(EngineRunState newState);

    /// 方向变化信号
    /// @param newDir 新方向
    void directionChanged(EngineDirection newDir);

    /// 起动失败信号
    /// @param reason 失败原因
    void startFailed(StartFailReason reason);

    /// 执行机构控制信号
    /// @param command 命令类型 ("START_VALVE", "STOP_VALVE", "AHEAD_REV", "ASTERN_REV", "FUEL_ON", "FUEL_OFF")
    void actuatorCommand(const QString &command, bool active);

    /// 报警信号
    /// @param alarmId   报警 ID
    /// @param message   报警描述
    void alarmTriggered(int alarmId, const QString &message);

private slots:
    /// 起动超时定时器槽
    void onStartTimeout();

    /// 换向超时定时器槽
    void onReversingTimeout();

    /// 状态机周期处理 (50ms)
    void onStateMachineTick();

private:
    // ===================== 状态机内部方法 =====================

    /// 检查起动条件
    /// @return true=所有条件满足
    bool checkStartConditions();

    /// 执行起动序列
    void executeStartSequence();

    /// 执行停车序列
    void executeStopSequence();

    /// 执行换向序列
    void executeReverseSequence();

    /// 起动成功处理
    void onStartSuccess();

    /// 起动失败处理
    void onStartFail(StartFailReason reason);

    /// 状态转换
    void setRunState(EngineRunState newState);
    void setDirection(EngineDirection newDir);

    // ---- 运行状态 ----
    EngineRunState  m_runState;           ///< 当前运行状态
    EngineDirection m_direction;          ///< 当前方向

    // ---- 换向状态 ----
    bool            m_reversingActive;     ///< 是否正在换向
    EngineDirection m_reverseTarget;       ///< 换向目标方向

    // ---- 起动控制 ----
    int             m_startAttemptCount;  ///< 连续起动计数
    StartFailReason m_lastFailReason;     ///< 上次起动失败原因
    bool            m_startValveOpened;   ///< 起动阀是否已打开

    // ---- 传感器数据缓存 ----
    float m_startAirPressure;             ///< 起动空气压力 (bar)
    float m_lubeOilPressure;              ///< 滑油压力 (bar)
    bool  m_turningGearDisengaged;        ///< 盘车机脱开
    bool  m_overspeedActive;              ///< 超速
    bool  m_engineRunning;                ///< 主机运转信号
    int   m_actualRpm;                    ///< 实际转速 (rpm)

    // ---- 定时器 ----
    QTimer *m_startTimeoutTimer;          ///< 起动超时定时器
    QTimer *m_reversingTimeoutTimer;      ///< 换向超时定时器
    QTimer *m_stateMachineTimer;         ///< 状态机周期定时器

    // ---- 参数 ----
    int   m_startTimeoutSec;              ///< 起动超时 (秒)
    int   m_maxStartAttempts;             ///< 最大连续起动次数
    float m_startAirPressureThreshold;    ///< 起动空气压力阈值 (bar)
    int   m_reversingTimeoutSec;          ///< 换向超时 (秒)
    int   m_runningRpmThreshold;          ///< 判定运转转速阈值 (rpm)
};

#endif // ACC20_ENGINE_LOGIC_H
