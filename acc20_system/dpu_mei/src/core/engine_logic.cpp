#include "engine_logic.h"
#include <QDebug>

// ============================================================
// ACC20 主机接口DPU — 主机遥控逻辑实现
// ============================================================

EngineLogic::EngineLogic(QObject *parent)
    : QObject(parent)
    , m_runState(ENGINE_STOPPED)
    , m_direction(DIR_STOP)
    , m_reversingActive(false)
    , m_reverseTarget(DIR_STOP)
    , m_startAttemptCount(0)
    , m_lastFailReason(START_FAIL_NONE)
    , m_startValveOpened(false)
    , m_startAirPressure(30.0f)
    , m_lubeOilPressure(4.0f)
    , m_turningGearDisengaged(true)
    , m_overspeedActive(false)
    , m_engineRunning(false)
    , m_actualRpm(0)
    , m_startTimeoutTimer(new QTimer(this))
    , m_reversingTimeoutTimer(new QTimer(this))
    , m_stateMachineTimer(new QTimer(this))
    , m_startTimeoutSec(30)
    , m_maxStartAttempts(3)
    , m_startAirPressureThreshold(15.0f)
    , m_reversingTimeoutSec(15)
    , m_runningRpmThreshold(20)
{
    // 起动超时定时器 (单次触发)
    m_startTimeoutTimer->setSingleShot(true);
    connect(m_startTimeoutTimer, &QTimer::timeout,
            this, &EngineLogic::onStartTimeout);

    // 换向超时定时器 (单次触发)
    m_reversingTimeoutTimer->setSingleShot(true);
    connect(m_reversingTimeoutTimer, &QTimer::timeout,
            this, &EngineLogic::onReversingTimeout);

    // 状态机周期定时器 (50ms)
    m_stateMachineTimer->setInterval(50);
    connect(m_stateMachineTimer, &QTimer::timeout,
            this, &EngineLogic::onStateMachineTick);
}

// ===================== 传感器数据更新 =====================

void EngineLogic::updateSensorData(float startAirPressure, float lubeOilPressure,
                                    bool turningGearOff, bool overspeed,
                                    bool engineRunning, int actualRpm)
{
    m_startAirPressure     = startAirPressure;
    m_lubeOilPressure      = lubeOilPressure;
    m_turningGearDisengaged = turningGearOff;
    m_overspeedActive      = overspeed;
    m_engineRunning        = engineRunning;
    m_actualRpm            = actualRpm;
}

// ===================== 控制命令 =====================

bool EngineLogic::requestStart()
{
    qDebug() << "[EngineLogic] 收到起动请求, 当前状态:"
             << m_runState << "方向:" << m_direction;

    // 只有在停车状态才能起动
    if (m_runState != ENGINE_STOPPED) {
        qDebug() << "[EngineLogic] 拒绝起动: 主机不在停车状态";
        return false;
    }

    // 检查超速
    if (m_overspeedActive) {
        qDebug() << "[EngineLogic] 拒绝起动: 超速保护激活";
        onStartFail(START_FAIL_OVERSPEED);
        return false;
    }

    // 检查是否超过最大起动次数
    if (m_startAttemptCount >= m_maxStartAttempts) {
        qDebug() << "[EngineLogic] 拒绝起动: 超过最大起动次数"
                 << m_maxStartAttempts;
        onStartFail(START_FAIL_MAX_ATTEMPTS);
        return false;
    }

    // 检查起动条件
    if (!checkStartConditions()) {
        return false;
    }

    // 执行起动
    executeStartSequence();
    return true;
}

void EngineLogic::requestStop()
{
    qDebug() << "[EngineLogic] 收到停车请求, 当前状态:" << m_runState;

    if (m_runState == ENGINE_STOPPED) {
        qDebug() << "[EngineLogic] 主机已处于停车状态";
        return;
    }

    // 如果正在起动, 取消起动
    if (m_runState == ENGINE_STARTING) {
        m_startTimeoutTimer->stop();
        emit actuatorCommand("START_VALVE", false);
        m_startValveOpened = false;
    }

    // 取消换向
    if (m_reversingActive) {
        m_reversingTimeoutTimer->stop();
        m_reversingActive = false;
        emit actuatorCommand("AHEAD_REV", false);
        emit actuatorCommand("ASTERN_REV", false);
    }

    executeStopSequence();
}

bool EngineLogic::requestReverse(EngineDirection targetDirection)
{
    qDebug() << "[EngineLogic] 收到换向请求, 目标方向:"
             << targetDirection << "当前方向:" << m_direction;

    // 不能换向到当前方向
    if (targetDirection == m_direction) {
        qDebug() << "[EngineLogic] 拒绝换向: 已在目标方向";
        return false;
    }

    // 只有在运转或停车状态才能换向
    if (m_runState != ENGINE_RUNNING && m_runState != ENGINE_STOPPED) {
        qDebug() << "[EngineLogic] 拒绝换向: 主机不在可换向状态";
        return false;
    }

    executeReverseSequence();
    return true;
}

void EngineLogic::emergencyStop()
{
    qDebug() << "[EngineLogic] *** 紧急停车 ***";

    // 停止所有定时器
    m_startTimeoutTimer->stop();
    m_reversingTimeoutTimer->stop();

    // 关闭所有执行机构
    emit actuatorCommand("START_VALVE", false);
    emit actuatorCommand("STOP_VALVE", true);
    emit actuatorCommand("AHEAD_REV", false);
    emit actuatorCommand("ASTERN_REV", false);
    emit actuatorCommand("FUEL_OFF", true);

    m_startValveOpened = false;
    m_reversingActive = false;

    setRunState(ENGINE_STOPPED);
    setDirection(DIR_STOP);

    emit alarmTriggered(1, "紧急停车已执行");
}

void EngineLogic::reset()
{
    qDebug() << "[EngineLogic] 复位";

    m_startAttemptCount = 0;
    m_lastFailReason = START_FAIL_NONE;
    m_reversingActive = false;
    m_startValveOpened = false;

    m_startTimeoutTimer->stop();
    m_reversingTimeoutTimer->stop();
}

// ===================== 起动条件检查 =====================

bool EngineLogic::checkStartConditions()
{
    // 检查起动空气压力
    if (m_startAirPressure < m_startAirPressureThreshold) {
        qDebug() << "[EngineLogic] 起动条件不满足: 起动空气压力不足"
                 << m_startAirPressure << "<" << m_startAirPressureThreshold;
        onStartFail(START_FAIL_LOW_AIR);
        return false;
    }

    // 检查盘车机
    if (!m_turningGearDisengaged) {
        qDebug() << "[EngineLogic] 起动条件不满足: 盘车机未脱开";
        onStartFail(START_FAIL_TURNING_GEAR);
        return false;
    }

    // 检查滑油压力
    if (m_lubeOilPressure < 2.0f) {
        qDebug() << "[EngineLogic] 起动条件不满足: 滑油压力过低"
                 << m_lubeOilPressure;
        onStartFail(START_FAIL_LOW_LUBE_OIL);
        return false;
    }

    return true;
}

// ===================== 起动序列 =====================

void EngineLogic::executeStartSequence()
{
    qDebug() << "[EngineLogic] 执行起动序列 (第"
             << (m_startAttemptCount + 1) << "次)";

    setRunState(ENGINE_STARTING);
    m_startAttemptCount++;

    // 打开起动电磁阀
    m_startValveOpened = true;
    emit actuatorCommand("START_VALVE", true);

    // 启动超时定时器
    m_startTimeoutTimer->start(m_startTimeoutSec * 1000);

    // 启动状态机定时器
    if (!m_stateMachineTimer->isActive()) {
        m_stateMachineTimer->start();
    }
}

// ===================== 停车序列 =====================

void EngineLogic::executeStopSequence()
{
    qDebug() << "[EngineLogic] 执行停车序列";

    setRunState(ENGINE_STOPPING);

    // 断油
    emit actuatorCommand("FUEL_OFF", true);
    emit actuatorCommand("STOP_VALVE", true);

    // 启动状态机定时器
    if (!m_stateMachineTimer->isActive()) {
        m_stateMachineTimer->start();
    }
}

// ===================== 换向序列 =====================

void EngineLogic::executeReverseSequence()
{
    qDebug() << "[EngineLogic] 执行换向序列, 目标方向:" << m_reverseTarget;

    m_reversingActive = true;
    m_reverseTarget = (m_direction == DIR_AHEAD) ? DIR_ASTERN : DIR_AHEAD;

    // 如果正在运转, 先停车
    if (m_runState == ENGINE_RUNNING) {
        executeStopSequence();
    }

    // 释放当前方向换向阀
    emit actuatorCommand("AHEAD_REV", false);
    emit actuatorCommand("ASTERN_REV", false);

    // 启动换向超时定时器
    m_reversingTimeoutTimer->start(m_reversingTimeoutSec * 1000);

    // 启动状态机定时器
    if (!m_stateMachineTimer->isActive()) {
        m_stateMachineTimer->start();
    }
}

// ===================== 起动成功 =====================

void EngineLogic::onStartSuccess()
{
    qDebug() << "[EngineLogic] 起动成功";

    // 关闭起动阀
    m_startValveOpened = false;
    emit actuatorCommand("START_VALVE", false);

    // 停止超时定时器
    m_startTimeoutTimer->stop();

    // 给油
    emit actuatorCommand("FUEL_ON", true);

    // 重置起动计数
    m_startAttemptCount = 0;

    setRunState(ENGINE_RUNNING);

    // 设置方向 (默认正车, 如果有换向请求则按换向目标)
    if (m_reversingActive) {
        setDirection(m_reverseTarget);
        m_reversingActive = false;
        m_reversingTimeoutTimer->stop();
    } else {
        setDirection(DIR_AHEAD);
    }
}

// ===================== 起动失败 =====================

void EngineLogic::onStartFail(StartFailReason reason)
{
    m_lastFailReason = reason;

    // 关闭起动阀
    m_startValveOpened = false;
    emit actuatorCommand("START_VALVE", false);

    // 停止超时定时器
    m_startTimeoutTimer->stop();

    QString msg;
    switch (reason) {
    case START_FAIL_LOW_AIR:       msg = "起动空气压力不足"; break;
    case START_FAIL_TURNING_GEAR:  msg = "盘车机未脱开"; break;
    case START_FAIL_LOW_LUBE_OIL: msg = "滑油压力过低"; break;
    case START_FAIL_TIMEOUT:      msg = "起动超时"; break;
    case START_FAIL_MAX_ATTEMPTS: msg = "超过最大起动次数"; break;
    case START_FAIL_OVERSPEED:    msg = "超速保护"; break;
    default:                      msg = "未知原因"; break;
    }

    qDebug() << "[EngineLogic] 起动失败:" << msg;
    emit startFailed(reason);
    emit alarmTriggered(static_cast<int>(reason), msg);

    setRunState(ENGINE_STOPPED);
}

// ===================== 状态机定时器槽 =====================

void EngineLogic::onStateMachineTick()
{
    switch (m_runState) {
    case ENGINE_STARTING:
        // 检查主机是否已达到运转转速
        if (m_actualRpm >= m_runningRpmThreshold || m_engineRunning) {
            onStartSuccess();
        }
        // 检查超速 (起动过程中)
        if (m_overspeedActive) {
            onStartFail(START_FAIL_OVERSPEED);
        }
        break;

    case ENGINE_STOPPING:
        // 检查主机是否已停车
        if (m_actualRpm == 0 && !m_engineRunning) {
            qDebug() << "[EngineLogic] 主机已停车";

            // 释放停车阀
            emit actuatorCommand("STOP_VALVE", false);

            setRunState(ENGINE_STOPPED);

            // 如果有换向请求, 执行换向
            if (m_reversingActive) {
                // 驱动目标方向换向阀
                if (m_reverseTarget == DIR_AHEAD) {
                    emit actuatorCommand("AHEAD_REV", true);
                } else {
                    emit actuatorCommand("ASTERN_REV", true);
                }
                setDirection(m_reverseTarget);
                m_reversingActive = false;
                m_reversingTimeoutTimer->stop();
                qDebug() << "[EngineLogic] 换向完成, 方向:" << m_direction;
            }
        }
        break;

    case ENGINE_RUNNING:
        // 运转中监测
        if (m_overspeedActive) {
            qDebug() << "[EngineLogic] 运转中超速保护触发!";
            emergencyStop();
        }
        break;

    case ENGINE_STOPPED:
        // 停车状态, 停止状态机定时器
        m_stateMachineTimer->stop();
        break;
    }
}

void EngineLogic::onStartTimeout()
{
    qDebug() << "[EngineLogic] 起动超时!" << m_startTimeoutSec << "秒";
    onStartFail(START_FAIL_TIMEOUT);
}

void EngineLogic::onReversingTimeout()
{
    qDebug() << "[EngineLogic] 换向超时!" << m_reversingTimeoutSec << "秒";
    m_reversingActive = false;
    emit actuatorCommand("AHEAD_REV", false);
    emit actuatorCommand("ASTERN_REV", false);
    emit alarmTriggered(10, "换向超时");
}

// ===================== 状态转换 =====================

void EngineLogic::setRunState(EngineRunState newState)
{
    if (m_runState != newState) {
        qDebug() << "[EngineLogic] 运行状态变化:"
                 << m_runState << "->" << newState;
        m_runState = newState;
        emit runStateChanged(newState);
    }
}

void EngineLogic::setDirection(EngineDirection newDir)
{
    if (m_direction != newDir) {
        qDebug() << "[EngineLogic] 方向变化:"
                 << m_direction << "->" << newDir;
        m_direction = newDir;
        emit directionChanged(newDir);
    }
}
