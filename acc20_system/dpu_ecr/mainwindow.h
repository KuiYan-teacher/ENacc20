#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QLabel>
#include <QPushButton>
#include <QStackedWidget>
#include <QTimer>
#include <QVBoxLayout>
#include "enums.h"

class EcrController;
class EngineDataModel;
class EcrMainPage;
class EcrAlarmPage;
class EcrEnginePage;

/// 集控室DPU主窗口
/// 包含按钮式车钟(PBT)、多功能面板(MPP)功能
/// 集成主机参数显示、报警管理、控制权管理
class MainWindow : public QMainWindow {
    Q_OBJECT

public:
    explicit MainWindow(EcrController *controller, QWidget *parent = nullptr);
    ~MainWindow();

private slots:
    // ===================== 数据更新 =====================
    void onRpmChanged(int current, int setpoint);
    void onControlPositionChanged(ControlPosition pos);
    void onSystemFlagsChanged();
    void onAlarmListChanged();

    // ===================== 页面切换 =====================
    void onMenuButtonClicked(int pageIndex);
    void onReturnHomeClicked();

private:
    void setupUi();
    void buildTopBar(QVBoxLayout *mainLayout);
    void buildMenuButtons(QVBoxLayout *mainLayout);
    void createPages();
    void connectBackend();
    void updateTopBar();

    EcrController *m_controller;
    EngineDataModel *m_dataModel;

    // ===================== 顶部状态栏 =====================
    QLabel *m_lblNodeName;
    QLabel *m_lblControlPos;
    QLabel *m_lblEngineState;
    QLabel *m_lblAlarmCount;

    // ===================== 页面容器 =====================
    QStackedWidget *m_pageStack;
    QList<QPushButton*> m_menuButtons;

    // ===================== 子页面 =====================
    EcrMainPage *m_mainPage;
    EcrAlarmPage *m_alarmPage;
    EcrEnginePage *m_enginePage;

    // ===================== 状态栏闪烁 =====================
    QTimer *m_statusFlashTimer;
};

#endif // MAINWINDOW_H
