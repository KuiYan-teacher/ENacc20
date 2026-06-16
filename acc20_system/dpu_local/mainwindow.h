#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QLabel>
#include <QPushButton>
#include <QStackedWidget>
#include <QTimer>
#include <QVBoxLayout>
#include "enums.h"

class LocalController;
class EngineDataModel;
class LocalMainPage;
class LocalControlPage;

/// 机旁DPU主窗口
/// 包含机旁应急操纵功能、直接主机控制、紧急停车
class MainWindow : public QMainWindow {
    Q_OBJECT

public:
    explicit MainWindow(LocalController *controller, QWidget *parent = nullptr);
    ~MainWindow();

private slots:
    // ===================== 数据更新 =====================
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

    LocalController *m_controller;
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
    LocalMainPage *m_mainPage;
    LocalControlPage *m_controlPage;

    // ===================== 状态栏闪烁 =====================
    QTimer *m_statusFlashTimer;
};

#endif // MAINWINDOW_H
