#ifndef LOCAL_MAIN_PAGE_H
#define LOCAL_MAIN_PAGE_H

#include <QWidget>
#include <QLabel>
#include <QPushButton>
#include "enums.h"

class EngineDataModel;

/// 机旁主页面
/// 显示基本主机状态信息
class LocalMainPage : public QWidget {
    Q_OBJECT

public:
    explicit LocalMainPage(EngineDataModel *model, QWidget *parent = nullptr);

signals:
    /// 返回主页
    void returnHomeRequested();

public slots:
    void retranslateUi();

private slots:
    void onRpmChanged(int current, int setpoint);
    void onFuelIndexChanged(int idx);
    void onAirPressureChanged(int bar);
    void onGearChanged(TelegraphGear gear);
    void onControlPositionChanged(ControlPosition pos);
    void onSystemFlagsChanged();
    void onAlarmListChanged();

private:
    void setupUi();
    void updateDisplays();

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

    // ===================== 按钮 =====================
    QPushButton *m_btnReturn;
};

#endif // LOCAL_MAIN_PAGE_H
