/*
 * @file control_position.h
 * @brief 控制权管理
 *
 * 三级控制权切换状态机(Bridge/ECR/Local)
 * 换位逻辑：
 *   - 机旁优先级最高，可无条件取得控制权
 *   - 集控室优先级其次
 *   - 驾驶台优先级最低
 * 转换开关：
 *   - 机旁开关(Local/Remote)决定是否允许遥控
 *   - 集控室开关(ECR/BR)决定遥控时由谁操作
 */
#ifndef CONTROL_POSITION_H
#define CONTROL_POSITION_H

#include <QObject>
#include <QTimer>
#include "engine_data.h"
#include "can_protocol.h"

/// 控制权切换状态机
/// 实现 Bridge/ECR/Local 三级控制权切换逻辑
/// 遵循船舶主机遥控系统的换位规则
class ControlPositionManager : public QObject {
    Q_OBJECT

public:
    explicit ControlPositionManager(QObject *parent = nullptr);

    /// 当前控制位置
    ControlPosition currentPosition() const { return m_currentPos; }

    /// 机旁转换开关位置
    LocalSwitchPosition localSwitchPosition() const { return m_localSwitch; }

    /// 集控室转换开关位置
    EcrSwitchPosition ecrSwitchPosition() const { return m_ecrSwitch; }

    /// 设置机旁转换开关位置
    void setLocalSwitchPosition(LocalSwitchPosition pos);

    /// 设置集控室转换开关位置
    void setEcrSwitchPosition(EcrSwitchPosition pos);

    /// 请求控制权（低优先级向高优先级请求需要确认）
    /// @return true 如果请求已发送（等待确认）
    bool requestControl(ControlPosition target);

    /// 确认控制权转让
    void confirmTransfer(ControlPosition from, ControlPosition to);

    /// 拒绝控制权转让
    void rejectTransfer(ControlPosition from, ControlPosition to);

    /// 强制切换（高优先级无条件取得控制权）
    /// 机旁可以无条件取得控制权
    void forceSwitch(ControlPosition pos);

    /// 是否正在切换中
    bool isSwitching() const { return m_switching; }

    /// 获取控制位置名称
    static QString positionName(ControlPosition pos);

    /// 获取优先级 (数值越大优先级越高)
    static int priority(ControlPosition pos) {
        switch (pos) {
        case CONTROL_LOCAL:  return 3;
        case CONTROL_ECR:    return 2;
        case CONTROL_BRIDGE: return 1;
        }
        return 0;
    }

    /// 检查是否需要确认才能切换
    /// 根据《操作位控制权.md》规则判断
    bool needsConfirmation(ControlPosition from, ControlPosition to) const;

signals:
    /// 控制权切换完成
    void controlChanged(ControlPosition previous, ControlPosition current);

    /// 收到控制权请求
    void transferRequested(ControlPosition from, ControlPosition to);

    /// 切换超时
    void transferTimeout(ControlPosition target);

    /// 切换被拒绝
    void transferRejected(ControlPosition from, ControlPosition to);

    /// 机旁转换开关位置变化
    void localSwitchChanged(LocalSwitchPosition pos);

    /// 集控室转换开关位置变化
    void ecrSwitchChanged(EcrSwitchPosition pos);

private slots:
    void onTransferTimeout();

private:
    /// 检查是否可以从from切换到to
    /// 高优先级可以无条件切换到低优先级
    /// 低优先级向高优先级切换需要确认
    bool canTransferTo(ControlPosition target) const;

    ControlPosition m_currentPos;
    ControlPosition m_requestedPos;
    LocalSwitchPosition m_localSwitch;
    EcrSwitchPosition m_ecrSwitch;
    bool m_switching;
    QTimer *m_timeoutTimer;

    static constexpr int TRANSFER_TIMEOUT_MS = 5000; ///< 切换超时（5秒）
};

#endif // CONTROL_POSITION_H
