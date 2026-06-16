/*
 * @file control_position.cpp
 * @brief 控制权管理实现 - 集控室模块
 *
 * 三级控制权切换状态机，遵循换位逻辑：
 * - 机旁优先级最高，可无条件取得控制权
 * - 集控室优先级其次
 * - 驾驶台优先级最低
 * - 低优先级向高优先级切换需要确认
 * - 高优先级向低优先级切换无需确认
 */
#include "control_position.h"
#include <QDebug>

ControlPositionManager::ControlPositionManager(QObject *parent)
    : QObject(parent)
    , m_currentPos(CONTROL_ECR)  // 集控室默认初始位置
    , m_requestedPos(CONTROL_ECR)
    , m_localSwitch(LOCAL_SWITCH_REMOTE)  // 默认允许遥控
    , m_ecrSwitch(ECR_SWITCH_ECR)          // 默认ECR控制
    , m_switching(false)
    , m_timeoutTimer(new QTimer(this))
{
    m_timeoutTimer->setSingleShot(true);
    connect(m_timeoutTimer, &QTimer::timeout,
            this, &ControlPositionManager::onTransferTimeout);
}

QString ControlPositionManager::positionName(ControlPosition pos)
{
    switch (pos) {
    case CONTROL_LOCAL:  return "Local";
    case CONTROL_ECR:    return "ECR";
    case CONTROL_BRIDGE: return "Bridge";
    default:             return "Unknown";
    }
}

void ControlPositionManager::setLocalSwitchPosition(LocalSwitchPosition pos)
{
    if (m_localSwitch == pos) return;

    qDebug() << "[ControlPos] Local switch changed:"
             << localSwitchCN(m_localSwitch) << "->" << localSwitchCN(pos);

    m_localSwitch = pos;
    emit localSwitchChanged(pos);

    // 机旁开关切换到Local位置时，机旁自动取得控制权
    if (pos == LOCAL_SWITCH_LOCAL && m_currentPos != CONTROL_LOCAL) {
        qDebug() << "[ControlPos] Local switch to LOCAL - forcing control to Local";
        forceSwitch(CONTROL_LOCAL);
    }
    // 机旁开关切换到Remote位置时，根据集控室开关决定控制位置
    else if (pos == LOCAL_SWITCH_REMOTE && m_currentPos == CONTROL_LOCAL) {
        // 机旁放弃控制权，转到集控室开关指定的位置
        ControlPosition target = (m_ecrSwitch == ECR_SWITCH_BRIDGE)
                                 ? CONTROL_BRIDGE : CONTROL_ECR;
        qDebug() << "[ControlPos] Local switch to REMOTE - yielding to"
                 << positionName(target);
        forceSwitch(target);
    }
}

void ControlPositionManager::setEcrSwitchPosition(EcrSwitchPosition pos)
{
    if (m_ecrSwitch == pos) return;

    qDebug() << "[ControlPos] ECR switch changed:"
             << ecrSwitchCN(m_ecrSwitch) << "->" << ecrSwitchCN(pos);

    m_ecrSwitch = pos;
    emit ecrSwitchChanged(pos);

    // 只有在遥控模式下（机旁开关在Remote位置），ECR开关才影响控制位置
    if (m_localSwitch == LOCAL_SWITCH_REMOTE) {
        // 如果当前控制位置是ECR或Bridge，根据开关位置调整
        if (m_currentPos == CONTROL_ECR || m_currentPos == CONTROL_BRIDGE) {
            ControlPosition target = (pos == ECR_SWITCH_BRIDGE)
                                     ? CONTROL_BRIDGE : CONTROL_ECR;
            // ECR开关切换：高优先级(ECR)向低优先级(Bridge)切换无需确认
            // 低优先级(Bridge)向高优先级(ECR)切换需要确认
            if (target != m_currentPos) {
                if (priority(target) > priority(m_currentPos)) {
                    // 向高优先级切换，需要请求确认
                    qDebug() << "[ControlPos] ECR switch requests control to"
                             << positionName(target) << "- needs confirmation";
                    requestControl(target);
                } else {
                    // 向低优先级切换，直接切换
                    qDebug() << "[ControlPos] ECR switch yields control to"
                             << positionName(target);
                    forceSwitch(target);
                }
            }
        }
    }
}

bool ControlPositionManager::canTransferTo(ControlPosition target) const
{
    // 目标位置与当前位置相同
    if (target == m_currentPos) return false;

    // 机旁开关在Local位置时，只有机旁可以控制
    if (m_localSwitch == LOCAL_SWITCH_LOCAL && target != CONTROL_LOCAL) {
        return false;
    }

    // 机旁开关在Remote位置时，ECR或Bridge可以控制
    // 但需要检查ECR开关位置
    if (m_localSwitch == LOCAL_SWITCH_REMOTE) {
        if (target == CONTROL_BRIDGE && m_ecrSwitch != ECR_SWITCH_BRIDGE) {
            // ECR开关不在Bridge位置，不能切换到Bridge
            return false;
        }
        if (target == CONTROL_ECR && m_ecrSwitch != ECR_SWITCH_ECR) {
            // ECR开关不在ECR位置，不能切换到ECR
            // 但如果是从更高优先级切换过来，可以接受
            if (priority(m_currentPos) <= priority(CONTROL_ECR)) {
                return false;
            }
        }
    }

    return true;
}

bool ControlPositionManager::needsConfirmation(ControlPosition from, ControlPosition to) const
{
    // 低优先级向高优先级切换需要确认
    // 高优先级向低优先级切换不需要确认
    return priority(to) > priority(from);
}

bool ControlPositionManager::requestControl(ControlPosition target)
{
    if (target == m_currentPos) {
        qDebug() << "[ControlPos] Already in" << positionName(target);
        return false;
    }

    if (!canTransferTo(target)) {
        qDebug() << "[ControlPos] Cannot transfer from"
                 << positionName(m_currentPos) << "to" << positionName(target);
        return false;
    }

    if (m_switching) {
        qDebug() << "[ControlPos] Transfer already in progress";
        return false;
    }

    qDebug() << "[ControlPos] Requesting transfer from"
             << positionName(m_currentPos) << "to" << positionName(target);

    // 检查是否需要确认
    if (needsConfirmation(m_currentPos, target)) {
        // 需要确认，启动超时定时器
        m_switching = true;
        m_requestedPos = target;
        m_timeoutTimer->start(TRANSFER_TIMEOUT_MS);
        emit transferRequested(m_currentPos, target);
        return true;
    } else {
        // 不需要确认，直接切换
        ControlPosition oldPos = m_currentPos;
        m_currentPos = target;
        qDebug() << "[ControlPos] Transfer completed to" << positionName(m_currentPos);
        emit controlChanged(oldPos, m_currentPos);
        return true;
    }
}

void ControlPositionManager::confirmTransfer(ControlPosition from, ControlPosition to)
{
    Q_UNUSED(from)
    if (m_switching && to == m_requestedPos) {
        m_timeoutTimer->stop();
        ControlPosition oldPos = m_currentPos;
        m_currentPos = to;
        m_switching = false;

        qDebug() << "[ControlPos] Transfer confirmed to" << positionName(m_currentPos);
        emit controlChanged(oldPos, m_currentPos);
    }
}

void ControlPositionManager::rejectTransfer(ControlPosition from, ControlPosition to)
{
    Q_UNUSED(from)
    if (m_switching && to == m_requestedPos) {
        m_timeoutTimer->stop();
        m_switching = false;

        qDebug() << "[ControlPos] Transfer rejected:"
                 << positionName(to);
        emit transferRejected(m_currentPos, to);
    }
}

void ControlPositionManager::forceSwitch(ControlPosition pos)
{
    if (pos == m_currentPos) return;

    m_timeoutTimer->stop();
    ControlPosition oldPos = m_currentPos;
    m_currentPos = pos;
    m_switching = false;

    qDebug() << "[ControlPos] Force switch to" << positionName(pos);
    emit controlChanged(oldPos, m_currentPos);
}

void ControlPositionManager::onTransferTimeout()
{
    qWarning() << "[ControlPos] Transfer to" << positionName(m_requestedPos)
               << "timed out!";
    m_switching = false;
    emit transferTimeout(m_requestedPos);
}
