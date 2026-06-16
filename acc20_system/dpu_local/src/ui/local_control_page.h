#ifndef LOCAL_CONTROL_PAGE_H
#define LOCAL_CONTROL_PAGE_H

#include <QWidget>
#include <QLabel>
#include <QPushButton>
#include "enums.h"

class EngineDataModel;

/// 机旁控制页面
/// 包含起动/停车/换向按钮、紧急停车按钮、控制权管理
class LocalControlPage : public QWidget {
    Q_OBJECT

public:
    explicit LocalControlPage(EngineDataModel *model, QWidget *parent = nullptr);

signals:
    /// 强制取得控制权
    void forceTakeControlRequested();

    /// 交出控制权到集控室
    void yieldToEcrRequested();

    /// 交出控制权到驾驶台
    void yieldToBridgeRequested();

    /// 起动
    void startRequested();

    /// 停车
    void stopRequested();

    /// 正车
    void aheadRequested();

    /// 倒车
    void asternRequested();

    /// 紧急停车
    void emergencyStopRequested();

    /// 返回主页
    void returnHomeRequested();

public slots:
    void retranslateUi();

private slots:
    void onControlPositionChanged(ControlPosition pos);
    void onSystemFlagsChanged();
    void onForceTakeControlClicked();
    void onYieldToEcrClicked();
    void onYieldToBridgeClicked();
    void onStartClicked();
    void onStopClicked();
    void onAheadClicked();
    void onAsternClicked();
    void onEmergencyStopClicked();
    void onReturnClicked();

private:
    void setupUi();
    void updateControlState();

    EngineDataModel *m_model;

    // ===================== 控制权按钮 =====================
    QPushButton *m_btnForceTakeControl;
    QPushButton *m_btnYieldToEcr;
    QPushButton *m_btnYieldToBridge;

    // ===================== 主机控制按钮 =====================
    QPushButton *m_btnStart;
    QPushButton *m_btnStop;
    QPushButton *m_btnAhead;
    QPushButton *m_btnAstern;

    // ===================== 紧急停车按钮 =====================
    QPushButton *m_btnEmergencyStop;

    // ===================== 状态显示 =====================
    QLabel *m_lblControlStatus;
    QLabel *m_lblEngineStatus;

    // ===================== 按钮 =====================
    QPushButton *m_btnReturn;
};

#endif // LOCAL_CONTROL_PAGE_H
