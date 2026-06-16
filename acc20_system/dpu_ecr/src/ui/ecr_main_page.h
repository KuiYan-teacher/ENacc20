#ifndef ECR_MAIN_PAGE_H
#define ECR_MAIN_PAGE_H

#include <QWidget>
#include <QLabel>
#include <QPushButton>
#include <QGridLayout>
#include "enums.h"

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

public slots:
    void retranslateUi();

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

private:
    void setupUi();
    void connectDataModel();
    void updateControlButtons();
    void updateAuxButtons();
    void updateGearButtons();
    void updateStatusIndicators();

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
};

#endif // ECR_MAIN_PAGE_H
