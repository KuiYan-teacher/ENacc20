/*
 * @file mainwindow.h
 * @brief 驾驶台主窗口
 *
 * 驾驶台DPU主界面，包含仪表、车钟手柄、控制按钮等
 * 对标 Kongsberg ACC20 驾驶台BMU(Bridge Manoeuvring Unit)
 */
#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QLabel>
#include <QPushButton>
#include <QHBoxLayout>
#include <QVBoxLayout>
#include <QTimer>
#include <QStackedWidget>
#include "src/ui/widgets/accgauge.h"
#include "src/ui/widgets/segmentbar.h"
#include "src/ui/widgets/ltulever.h"
#include "src/core/engine_data.h"

class BridgeController;
class EngineDataModel;
class AlarmManager;
class PrinterProtocol;
class AcpAlarmPage;
class AcpLimiterPage;
class AcpControlPage;
class AcpMiscPage;

class MainWindow : public QMainWindow {
    Q_OBJECT

public:
    explicit MainWindow(BridgeController *controller, QWidget *parent = nullptr);
    ~MainWindow();

public slots:
    // 控制权请求确认（外部连接）
    void onTransferRequested(int from, int to);

    // 转换开关状态更新
    void onSwitchStatesChanged(int local, int ecr);

private slots:
    // 后端 -> UI 更新
    void onRpmChanged(int current, int setpoint);
    void onLeverPositionChanged(int pos);
    void onFuelIndexChanged(int idx);
    void onAirPressureChanged(int bar);
    void onControlPositionChanged(ControlPosition pos);
    void onAuxStateChanged(AuxTelegraphState state);
    void onGearChanged(TelegraphGear gear);
    void onSystemFlagsChanged();
    void onAlarmListChanged();

    // UI 操作 -> 后端
    void onLeverDragged(int value);
    void onLeverChangeFinished(int value);
    void onBridgeBtnClicked();
    void onEcrBtnClicked();
    void onLocalBtnClicked();
    void onEmergencyStopClicked();
    void onCancelShutdownClicked();
    void onCancelSlowdownClicked();
    void onCancelLimitsClicked();
    void onInCommandClicked();
    void onSoundOffClicked();
    void onAlarmAcknClicked();

    // 副车钟按钮
    void onAuxAtSeaClicked();
    void onAuxStandByClicked();
    void onAuxFweClicked();

    // 菜单页面切换
    void onMenuButtonClicked(int pageIndex);
    void onReturnHomeClicked();

    // 控制权请求确认
    void onConfirmTransferClicked();
    void onRejectTransferClicked();
    void onTransferCountdownTick();
    void onTransferFlashTick();
    void resetTransferButtonsStyle();
    void hideTransferRequest();

private:
    void setupUi();
    void buildLeftPanel(QHBoxLayout *mainLayout);
    void buildScreenArea(QVBoxLayout *leftLayout);
    void buildBottomButtons(QVBoxLayout *leftLayout);
    void buildLtuPanel(QHBoxLayout *mainLayout);
    void connectBackend();
    void createMenuPages();
    void updateTopBarStatus();
    void updateControlButtons();
    void updateAuxButtons();
    void updateLeverControl();
    void updateSwitchDisplay();

    BridgeController *m_controller;
    EngineDataModel *m_dataModel;
    AlarmManager *m_alarmMgr;
    PrinterProtocol *m_printer;

    // ===================== 仪表控件 =====================
    AccGauge *m_gaugeRpm;
    AccGauge *m_gaugeAir;
    AccGauge *m_gaugeFuel;
    SegmentBar *m_barSetp;
    SegmentBar *m_barLever;
    LTULever *m_ltuSlider;

    // ===================== 状态标签 =====================
    QLabel *m_lblAtSea;
    QLabel *m_lblBridge;
    QLabel *m_lblEngReady;
    QLabel *m_lblSysReady;

    // ===================== 控制权按钮 =====================
    QPushButton *m_btnBridge;
    QPushButton *m_btnEcr;
    QPushButton *m_btnLocal;

    // ===================== 副车钟按钮 =====================
    QPushButton *m_btnAuxAtSea;
    QPushButton *m_btnAuxStandBy;
    QPushButton *m_btnAuxFwe;

    // ===================== 错向报警 =====================
    QLabel *m_lblWrongWay;

    // ===================== 报警状态 =====================
    QLabel *m_lblAlarmCount;
    QLabel *m_lblBuzzerIndicator;
    QTimer *m_buzzerFlashTimer;
    bool m_buzzerActive;

    // ===================== 菜单页面 =====================
    QStackedWidget *m_menuStack;
    QList<QPushButton*> m_menuButtons;
    int m_currentMenuPage;

    // ===================== 子页面 =====================
    AcpAlarmPage *m_alarmPage;
    AcpLimiterPage *m_limiterPage;
    AcpControlPage *m_controlPage;
    AcpMiscPage *m_miscPage;

    // ===================== 屏幕区域主Widget =====================
    QWidget *m_mainPage;
    bool m_isHomePage;

    // ===================== 状态栏闪烁 =====================
    QTimer *m_statusFlashTimer;

    // ===================== 转换开关状态显示 =====================
    QLabel *m_lblLocalSwitch;
    QLabel *m_lblEcrSwitch;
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

#endif // MAINWINDOW_H
