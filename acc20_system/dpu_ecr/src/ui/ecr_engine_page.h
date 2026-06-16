#ifndef ECR_ENGINE_PAGE_H
#define ECR_ENGINE_PAGE_H

#include <QWidget>
#include <QLabel>
#include <QProgressBar>
#include "enums.h"

class EngineDataModel;
class QPushButton;

/// 集控室主机参数页面
/// 显示详细的主机运行参数
class EcrEnginePage : public QWidget {
    Q_OBJECT

public:
    explicit EcrEnginePage(EngineDataModel *model, QWidget *parent = nullptr);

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
    void onReturnClicked();

private:
    void setupUi();
    void updateDisplays();

    EngineDataModel *m_model;

    // ===================== 转速显示 =====================
    QLabel *m_lblCurrentRpm;
    QLabel *m_lblSetpointRpm;
    QLabel *m_lblRpmDirection;

    // ===================== 进度条 =====================
    QProgressBar *m_barRpm;
    QProgressBar *m_barFuel;
    QProgressBar *m_barAir;

    // ===================== 状态显示 =====================
    QLabel *m_lblGear;
    QLabel *m_lblControlPos;
    QLabel *m_lblEngineState;
    QLabel *m_lblStartAirDetail;
    QLabel *m_lblFuelDetail;

    // ===================== 按钮 =====================
    QPushButton *m_btnReturn;
};

#endif // ECR_ENGINE_PAGE_H
