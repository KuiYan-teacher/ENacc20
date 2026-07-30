#ifndef ECR_MAIN_PAGE_H
#define ECR_MAIN_PAGE_H

#include <QWidget>
#include <QLabel>
#include <QPushButton>
#include <QGridLayout>
#include <QTimer>
#include "enums.h"
#include "../../../common/can_protocol.h"

class EngineDataModel;
class EcrController;

/// 集控室主页面
/// 包含按钮式车钟(PBT)、主机状态显示、控制权按钮、辅车钟
class EcrMainPage : public QWidget {
    Q_OBJECT

public:
    explicit EcrMainPage(EngineDataModel *model, QWidget *parent = nullptr);

    /// 设置控制器引用（用于发送操作命令）
    void setController(EcrController *controller) { m_controller = controller; }

signals:
    /// 车钟按钮被点击
    void telegraphGearSelected(TelegraphGear gear);

    /// 控制权切换请求
    void controlChangeRequested(ControlPosition target);

    /// 辅车钟状态切换
    void auxTelegraphChanged(AuxTelegraphState state);

    /// 紧急停车
    void emergencyStopRequested();

    /// 返回主页
    void returnHomeRequested();

    /// 确认控制权切换
    void confirmControlTransfer(int toPosition);

    /// 拒绝控制权切换
    void rejectControlTransfer(int toPosition);

    /// 设置机旁转换开关位置
    void setLocalSwitchPosition(LocalSwitchPosition pos);

    /// 设置集控室转换开关位置
    void setEcrSwitchPosition(EcrSwitchPosition pos);

    /// 请求控制权（从驾驶台切换到集控室）
    void requestControlFromBridge();

public slots:
    void retranslateUi();

    /// 收到控制权请求
    void onTransferRequested(int from, int to);

    /// 更新转换开关状态显示
    void onSwitchStatesChanged(LocalSwitchPosition local, EcrSwitchPosition ecr);
    void hideTransferRequest();

private slots:
    void onRpmChanged(int current, int setpoint);
    void onLeverPositionChanged(int pos);
    void onFuelIndexChanged(int idx);
    void onAirPressureChanged(int bar);
    void onControlPositionChanged(ControlPosition pos);
    void onAuxStateChanged(AuxTelegraphState state);
    void onGearChanged(TelegraphGear gear);
    void onSystemFlagsChanged();

    void onGearButtonClicked(int gearIndex);
    void onBridgeBtnClicked();
    void onEcrBtnClicked();
    void onLocalBtnClicked();
    void onEmergencyStopClicked();
    void onAuxAtSeaClicked();
    void onAuxStandByClicked();
    void onAuxFweClicked();

    void onConfirmTransferClicked();
    void onRejectTransferClicked();
    void onTransferCountdownTick();
    void onRequestControlClicked();
    void onTransferFlashTick();
    void resetTransferButtonsStyle();

    void onLocalSwitchLocalClicked();
    void onLocalSwitchRemoteClicked();
    void onEcrSwitchEcrClicked();
    void onEcrSwitchBridgeClicked();

private:
    void setupUi();
    void connectDataModel();
    void updateControlButtons();
    void updateAuxButtons();
    void updateGearButtons();
    void updateStatusIndicators();
    void updateSwitchButtons();

    EngineDataModel *m_model;
    EcrController *m_controller;

    // ===================== 转速显示 =====================
    QLabel *m_lblCurrentRpm;
    QLabel *m_lblSetpointRpm;
    QLabel *m_lblLeverPos;
    QLabel *m_lblFuelIndex;
    QLabel *m_lblAirPressure;

    // ===================== 按钮式车钟 =====================
    QList<QPushButton*> m_gearButtons;
    QPushButton *m_btnGearHighlight;

    // ===================== 控制权按钮 =====================
    QPushButton *m_btnBridge;
    QPushButton *m_btnEcr;
    QPushButton *m_btnLocal;
    QPushButton *m_btnRequestControl;

    // ===================== 辅车钟按钮 =====================
    QPushButton *m_btnAuxAtSea;
    QPushButton *m_btnAuxStandBy;
    QPushButton *m_btnAuxFwe;

    // ===================== 状态指示灯 =====================
    QLabel *m_lblEngReady;
    QLabel *m_lblSysReady;
    QLabel *m_lblAtSea;
    QLabel *m_lblEcrControl;
    QLabel *m_lblWrongWay;
    QLabel *m_lblEmergencyStop;

    // ===================== 紧急停车按钮 =====================
    QPushButton *m_btnEmergencyStop;

    // ===================== 转换开关 =====================
    QLabel *m_lblLocalSwitchTitle;
    QPushButton *m_btnLocalSwitchLocal;
    QPushButton *m_btnLocalSwitchRemote;
    QLabel *m_lblEcrSwitchTitle;
    QPushButton *m_btnEcrSwitchEcr;
    QPushButton *m_btnEcrSwitchBridge;
    LocalSwitchPosition m_localSwitch;
    EcrSwitchPosition m_ecrSwitch;

    // ===================== 控制权请求确认 =====================
    QWidget *m_transferRequestWidget;
    QLabel *m_transferRequestLabel;
    QPushButton *m_btnConfirmTransfer;
    QPushButton *m_btnRejectTransfer;
    QTimer *m_transferCountdownTimer;
    QTimer *m_transferFlashTimer;
    int m_transferCountdown;
    ControlPosition m_pendingTransferFrom;
    ControlPosition m_pendingTransferTo;
};

#endif // ECR_MAIN_PAGE_H
