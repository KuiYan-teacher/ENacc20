#include "control_authority.h"

ControlAuthorityManager::ControlAuthorityManager(QObject *parent)
    : QObject(parent)
    , m_currentPosition(CONTROL_BRIDGE)
    , m_stateVersion(0)
    , m_lastTransactionId(0)
{
}

bool ControlAuthorityManager::isValidPosition(ControlPosition position)
{
    return position == CONTROL_LOCAL ||
           position == CONTROL_ECR ||
           position == CONTROL_BRIDGE;
}

DpuNodeId ControlAuthorityManager::primaryNodeForPosition(ControlPosition position)
{
    switch (position) {
    case CONTROL_LOCAL:  return NODE_LCP;
    case CONTROL_ECR:    return NODE_MPP;
    case CONTROL_BRIDGE: return NODE_ACP;
    }
    return NODE_BROADCAST;
}

bool ControlAuthorityManager::reject(const QString &reason, QString *error)
{
    if (error) {
        *error = reason;
    }
    emit transferRejected(reason);
    return false;
}

bool ControlAuthorityManager::applyTransfer(const CanMsgTransferReq &message,
                                            DpuNodeId sourceNode,
                                            QString *error)
{
    const auto from = static_cast<ControlPosition>(message.fromPosition);
    const auto to = static_cast<ControlPosition>(message.toPosition);
    const auto type = static_cast<TransferRequestType>(message.requestType);

    if (!isValidPosition(from) || !isValidPosition(to)) {
        return reject(QStringLiteral("控制位置字段非法"), error);
    }

    if (type == TRANSFER_REQUEST || type == TRANSFER_REJECT ||
        type == TRANSFER_CANCEL) {
        return true;
    }

    if (type == TRANSFER_FORCE) {
        if (sourceNode != NODE_LCP || to != CONTROL_LOCAL) {
            return reject(QStringLiteral("只有 LCP 可以强制切换到机旁"), error);
        }
    } else if (type != TRANSFER_ACCEPT && type != TRANSFER_COMMIT) {
        return reject(QStringLiteral("未知控制权事务类型"), error);
    } else {
        const DpuNodeId fromNode = primaryNodeForPosition(from);
        const DpuNodeId toNode = primaryNodeForPosition(to);
        if (sourceNode != fromNode && sourceNode != toNode &&
            sourceNode != NODE_ACP) {
            return reject(QStringLiteral("控制权提交来源节点非法"), error);
        }
    }

    if (message.stateVersion != 0 &&
        message.stateVersion <= m_stateVersion) {
        return reject(QStringLiteral("控制权状态版本过期"), error);
    }
    if (message.transactionId != 0 &&
        message.transactionId == m_lastTransactionId &&
        to == m_currentPosition) {
        return true; // 幂等重放
    }

    const ControlPosition previous = m_currentPosition;
    m_currentPosition = to;
    m_stateVersion = message.stateVersion != 0
                   ? message.stateVersion
                   : static_cast<uint16_t>(m_stateVersion + 1);
    m_lastTransactionId = message.transactionId;
    if (previous != m_currentPosition) {
        emit authorityChanged(previous, m_currentPosition, m_stateVersion);
    }
    return true;
}

bool ControlAuthorityManager::isCommandSourceAuthorized(DpuNodeId sourceNode) const
{
    switch (m_currentPosition) {
    case CONTROL_LOCAL:
        return sourceNode == NODE_LCP;
    case CONTROL_ECR:
        return sourceNode == NODE_MPP || sourceNode == NODE_PBT;
    case CONTROL_BRIDGE:
        return sourceNode == NODE_ACP || sourceNode == NODE_LTU ||
               sourceNode == NODE_LTU2 || sourceNode == NODE_BWU;
    }
    return false;
}

bool ControlAuthorityManager::isEngineCommandAuthorized(
    DpuNodeId sourceNode, EngineCommandType command) const
{
    if (sourceNode == NODE_ESU) {
        return true;
    }
    if (command == CMD_ESTOP) {
        return sourceNode == NODE_LCP || sourceNode == NODE_MPP ||
               sourceNode == NODE_ACP;
    }
    return isCommandSourceAuthorized(sourceNode);
}
