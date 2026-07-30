#ifndef ACC20_CONTROL_AUTHORITY_H
#define ACC20_CONTROL_AUTHORITY_H

#include <QObject>
#include "can_protocol.h"

/// 单一控制权状态模型。各执行节点使用同一规则校验命令来源。
class ControlAuthorityManager : public QObject {
    Q_OBJECT

public:
    explicit ControlAuthorityManager(QObject *parent = nullptr);

    ControlPosition currentPosition() const { return m_currentPosition; }
    uint16_t stateVersion() const { return m_stateVersion; }

    /// 应用控制权事务。REQUEST/REJECT/CANCEL 不改变已提交状态。
    bool applyTransfer(const CanMsgTransferReq &message, DpuNodeId sourceNode,
                       QString *error = nullptr);

    /// 当前控制位置是否允许该节点发送普通主机命令。
    bool isCommandSourceAuthorized(DpuNodeId sourceNode) const;

    /// 安全命令授权。ESU 始终有效，紧停也允许当前三个操作站触发。
    bool isEngineCommandAuthorized(DpuNodeId sourceNode,
                                   EngineCommandType command) const;

    static DpuNodeId primaryNodeForPosition(ControlPosition position);
    static bool isValidPosition(ControlPosition position);

signals:
    void authorityChanged(ControlPosition previous, ControlPosition current,
                          uint16_t stateVersion);
    void transferRejected(const QString &reason);

private:
    bool reject(const QString &reason, QString *error);

    ControlPosition m_currentPosition;
    uint16_t m_stateVersion;
    uint16_t m_lastTransactionId;
};

#endif // ACC20_CONTROL_AUTHORITY_H
