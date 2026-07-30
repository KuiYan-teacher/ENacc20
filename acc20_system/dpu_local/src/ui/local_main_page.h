#ifndef LOCAL_MAIN_PAGE_H
#define LOCAL_MAIN_PAGE_H

#include <QWidget>
#include <QLabel>
#include <QPushButton>
#include <QTimer>
#include <QDebug>
#include "enums.h"
#include "../../../common/can_protocol.h"

class EngineDataModel;

/// 机旁主页面
/// 显示基本主机状态信息，包含转换开关和控制权确认功能
class LocalMainPage : public QWidget {
    Q_OBJECT

public:
    explicit LocalMainPage(EngineDataModel *model, QWidget *parent = nullptr);

signals:
    void returnHomeRequested();

    void setLocalSwitchPosition(LocalSwitchPosition pos);
    void setEcrSwitchPosition(EcrSwitchPosition pos);

    void confirmControlTransfer(int toPosition);
    void rejectControlTransfer(int toPosition);

    void forceTakeControl();
    void yieldControl();

public slots:
    void retranslateUi();

    void onTransferRequested(int from, int to);
    void onSwitchStatesChanged(LocalSwitchPosition local, EcrSwitchPosition ecr);

private slots:
    void onRpmChanged(int current, int setpoint);
    void onFuelIndexChanged(int idx);
    void onAirPressureChanged(int bar);
    void onGearChanged(TelegraphGear gear);
    void onControlPositionChanged(ControlPosition pos);
    void onSystemFlagsChanged();
    void onAlarmListChanged();

    void onLocalSwitchLocalClicked();
    void onLocalSwitchRemoteClicked();
    void onEcrSwitchEcrClicked();
    void onEcrSwitchBridgeClicked();

    void onConfirmTransferClicked();
    void onRejectTransferClicked();
    void onTransferCountdownTick();
    void hideTransferRequest();

    void onForceTakeControlClicked();
    void onYieldControlClicked();

private:
    void setupUi();
    void updateDisplays();
    void updateSwitchButtons();

    EngineDataModel *m_model;

    // ===================== 主机状态显示 =====================
    QLabel *m_lblCurrentRpm;
    QLabel *m_lblSetpointRpm;
    QLabel *m_lblGear;
    QLabel *m_lblDirection;
    QLabel *m_lblFuelIndex;
    QLabel *m_lblAirPressure;

    // ===================== 系统状态 =====================
    QLabel *m_lblEngineReady;
    QLabel *m_lblSystemReady;
    QLabel *m_lblControlPos;
    QLabel *m_lblEmergencyStop;
    QLabel *m_lblWrongWay;
    QLabel *m_lblAlarmCount;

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
    int m_transferCountdown;
    ControlPosition m_pendingTransferFrom;
    ControlPosition m_pendingTransferTo;

    // ===================== 控制权操作按钮 =====================
    QPushButton *m_btnForceTakeControl;
    QPushButton *m_btnYieldControl;

    // ===================== 按钮 =====================
    QPushButton *m_btnReturn;
};

#endif // LOCAL_MAIN_PAGE_H
