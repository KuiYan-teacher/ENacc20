/*
 * @file mainwindow.cpp
 * @brief 驾驶台主窗口实现
 *
 * 驾驶台DPU主界面，包含仪表、车钟手柄、控制按钮等
 * 对标 Kongsberg ACC20 驾驶台BMU(Bridge Manoeuvring Unit)
 */
#include "mainwindow.h"
#include "src/core/bridge_controller.h"
#include "src/core/engine_data.h"
#include "src/core/alarm_manager.h"
#include "src/core/control_position.h"
#include "src/ui/acp_alarm_page.h"
#include "src/ui/acp_limiter_page.h"
#include "src/ui/acp_control_page.h"
#include "src/ui/acp_misc_page.h"
#include "src/comm/printer_protocol.h"

#include <QHBoxLayout>
#include <QVBoxLayout>
#include <QGridLayout>
#include <QPushButton>
#include <QLabel>
#include <QMessageBox>
#include <cmath>

// ============================================================
// 构造函数
// ============================================================
MainWindow::MainWindow(BridgeController *controller, QWidget *parent)
    : QMainWindow(parent)
    , m_controller(controller)
    , m_dataModel(controller->dataModel())
    , m_alarmMgr(controller->alarmManager())
    , m_buzzerActive(false)
    , m_currentMenuPage(0)
    , m_isHomePage(true)
    , m_transferCountdown(5)
    , m_pendingTransferFrom(CONTROL_BRIDGE)
    , m_pendingTransferTo(CONTROL_BRIDGE)
    , m_localSwitch(LOCAL_SWITCH_REMOTE)
    , m_ecrSwitch(ECR_SWITCH_BRIDGE)
{
    // 创建子模块
    m_printer = new PrinterProtocol(this);

    setupUi();
    createMenuPages();
    connectBackend();

    // 初始化
    m_ltuSlider->setValue(0);
    updateTopBarStatus();
    updateControlButtons();
    updateAuxButtons();
    updateLeverControl();
    updateSwitchDisplay();
}

MainWindow::~MainWindow() {}

// ============================================================
// UI 构建
// ============================================================
void MainWindow::setupUi()
{
    resize(1000, 680);
    setWindowTitle(tr("AutoChief C20 — Bridge DPU (ACP+LTU)"));

    QWidget *central = new QWidget(this);
    central->setStyleSheet("background-color: #838a90;");
    setCentralWidget(central);

    QHBoxLayout *mainLayout = new QHBoxLayout(central);
    mainLayout->setContentsMargins(12, 12, 12, 12);
    mainLayout->setSpacing(14);

    buildLeftPanel(mainLayout);
    buildLtuPanel(mainLayout);
}

void MainWindow::buildLeftPanel(QHBoxLayout *mainLayout)
{
    QWidget *leftPanel = new QWidget();
    QVBoxLayout *leftLayout = new QVBoxLayout(leftPanel);
    leftLayout->setContentsMargins(0, 0, 0, 0);

    buildScreenArea(leftLayout);
    buildBottomButtons(leftLayout);

    mainLayout->addWidget(leftPanel, 4);
}

void MainWindow::buildScreenArea(QVBoxLayout *leftLayout)
{
    // 屏幕区域使用 QStackedWidget 切换主页/菜单页面
    m_menuStack = new QStackedWidget();
    m_menuStack->setStyleSheet(
        "background-color: #4b5861; border: 3px inset #333;");

    // ---- 主页（仪表显示）----
    m_mainPage = new QWidget();
    QVBoxLayout *screenLayout = new QVBoxLayout(m_mainPage);
    screenLayout->setSpacing(10);
    screenLayout->setContentsMargins(10, 10, 10, 10);

    // 顶部状态栏
    QHBoxLayout *topBar = new QHBoxLayout();
    topBar->setSpacing(6);

    m_lblAtSea = new QLabel(tr("At Sea"));
    m_lblBridge = new QLabel(tr("Bridge"));
    m_lblEngReady = new QLabel(tr("Eng Ready"));
    m_lblSysReady = new QLabel(tr("System Ready"));
    m_lblLocalSwitch = new QLabel(tr("Local: Remote"));
    m_lblEcrSwitch = new QLabel(tr("ECR: BR"));

    QList<QLabel*> statusLabels = {m_lblAtSea, m_lblBridge, m_lblEngReady, m_lblSysReady, m_lblLocalSwitch, m_lblEcrSwitch};
    for (auto *lbl : statusLabels) {
        lbl->setStyleSheet(
            "background-color: #aeb5b9; color: black;"
            "border: 1px solid #111; padding: 6px;");
        lbl->setAlignment(Qt::AlignCenter);
        lbl->setWordWrap(true);
        lbl->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);
        lbl->setFont(QFont("Arial", 7, QFont::Bold));
        topBar->addWidget(lbl);
    }
    screenLayout->addLayout(topBar);

    // 仪表核心区
    QHBoxLayout *coreDisplay = new QHBoxLayout();
    coreDisplay->setSpacing(14);

    m_gaugeRpm = new AccGauge(tr("ME RPM"), tr("rpm"), -120, 120);
    m_gaugeRpm->setMinimumSize(220, 170);
    m_gaugeRpm->setStatus(tr("Stop"));
    coreDisplay->addWidget(m_gaugeRpm, 2);

    QVBoxLayout *middleGauges = new QVBoxLayout();
    middleGauges->setSpacing(8);
    m_gaugeAir = new AccGauge(tr("START AIR PRESS"), tr("bar"), 0, 40);
    m_gaugeFuel = new AccGauge(tr("FUEL INDEX"), tr("%"), 0, 100);
    middleGauges->addWidget(m_gaugeAir);
    middleGauges->addWidget(m_gaugeFuel);
    coreDisplay->addLayout(middleGauges, 1);

    QHBoxLayout *barsLayout = new QHBoxLayout();
    barsLayout->setSpacing(8);
    m_barSetp = new SegmentBar(tr("SETP"), -120, 120);
    m_barSetp->setMinimumSize(60, 220);
    m_barLever = new SegmentBar(tr("LEVER"), -120, 120);
    m_barLever->setMinimumSize(60, 220);
    barsLayout->addWidget(m_barSetp);

    QVBoxLayout *scaleTexts = new QVBoxLayout();
    scaleTexts->setContentsMargins(0, 30, 0, 30);
    QStringList scaleVals = {"120","96","72","48","24","0","-24","-48","-72","-96","-120"};
    for (const auto &v : scaleVals) {
        QLabel *l = new QLabel(v);
        l->setStyleSheet("border: none; color: white;");
        l->setAlignment(Qt::AlignCenter);
        l->setFont(QFont("Arial", 6));
        scaleTexts->addWidget(l);
    }
    barsLayout->addLayout(scaleTexts);
    barsLayout->addWidget(m_barLever);
    coreDisplay->addLayout(barsLayout, 1);
    screenLayout->addLayout(coreDisplay);

    // 报警指示灯条
    QHBoxLayout *alarmBar = new QHBoxLayout();
    alarmBar->setSpacing(8);
    m_lblAlarmCount = new QLabel(tr("No Alarms"));
    m_lblAlarmCount->setStyleSheet(
        "background-color: #333; color: #0f0; border:1px solid #555; padding: 3px 10px;");
    m_lblAlarmCount->setFont(QFont("Arial", 9, QFont::Bold));
    m_lblBuzzerIndicator = new QLabel("");
    m_lblBuzzerIndicator->setFixedSize(24, 24);
    m_lblBuzzerIndicator->setStyleSheet(
        "background-color: #333; border:1px solid #555; border-radius:12px;");
    alarmBar->addWidget(m_lblAlarmCount);
    alarmBar->addStretch();
    alarmBar->addWidget(m_lblBuzzerIndicator);
    screenLayout->addLayout(alarmBar);

    // 控制权请求确认区域（初始隐藏）
    m_transferRequestWidget = new QWidget();
    m_transferRequestWidget->setStyleSheet(
        "background-color: #ff5722; border: 3px solid #bf360c; border-radius: 10px;"
        "padding: 8px;");
    QVBoxLayout *transferLayout = new QVBoxLayout(m_transferRequestWidget);
    transferLayout->setContentsMargins(12, 10, 12, 10);
    transferLayout->setSpacing(8);

    QLabel *transferTitle = new QLabel(tr("⚠ Control Transfer Request"));
    transferTitle->setStyleSheet("color: white; font-size: 14px; font-weight: bold;");
    transferTitle->setAlignment(Qt::AlignCenter);
    transferLayout->addWidget(transferTitle);

    m_transferRequestLabel = new QLabel();
    m_transferRequestLabel->setStyleSheet("color: white; font-size: 12px; font-weight: bold;");
    m_transferRequestLabel->setAlignment(Qt::AlignCenter);
    m_transferRequestLabel->setWordWrap(true);
    transferLayout->addWidget(m_transferRequestLabel);

    QHBoxLayout *transferBtnLayout = new QHBoxLayout();
    transferBtnLayout->setSpacing(12);

    m_btnConfirmTransfer = new QPushButton(tr("Confirm"));
    m_btnConfirmTransfer->setMinimumSize(90, 38);
    m_btnConfirmTransfer->setStyleSheet(
        "QPushButton { background-color: #4CAF50; color: white; border: none; "
        "border-radius: 6px; padding: 8px 20px; font-weight: bold; font-size: 12px; }"
        "QPushButton:hover { background-color: #66BB6A; }"
        "QPushButton:pressed { background-color: #388E3C; }");

    m_btnRejectTransfer = new QPushButton(tr("Reject"));
    m_btnRejectTransfer->setMinimumSize(90, 38);
    m_btnRejectTransfer->setStyleSheet(
        "QPushButton { background-color: #f44336; color: white; border: none; "
        "border-radius: 6px; padding: 8px 20px; font-weight: bold; font-size: 12px; }"
        "QPushButton:hover { background-color: #ef5350; }"
        "QPushButton:pressed { background-color: #D32F2F; }");

    transferBtnLayout->addWidget(m_btnConfirmTransfer);
    transferBtnLayout->addWidget(m_btnRejectTransfer);
    transferLayout->addLayout(transferBtnLayout);

    m_transferRequestWidget->setVisible(false);
    screenLayout->addWidget(m_transferRequestWidget);

    // 控制权请求确认
    m_transferCountdownTimer = new QTimer(this);
    m_transferFlashTimer = new QTimer(this);
    connect(m_btnConfirmTransfer, &QPushButton::clicked, this, &MainWindow::onConfirmTransferClicked);
    connect(m_btnRejectTransfer, &QPushButton::clicked, this, &MainWindow::onRejectTransferClicked);
    connect(m_transferCountdownTimer, &QTimer::timeout, this, &MainWindow::onTransferCountdownTick);
    connect(m_transferFlashTimer, &QTimer::timeout, this, &MainWindow::onTransferFlashTick);

    // 底部菜单按钮
    QHBoxLayout *menuLayout = new QHBoxLayout();
    menuLayout->setSpacing(8);
    QStringList menus = {tr("Alarms\nSafety System"), tr("Limiters\nEngine State"),
                         tr("Control Pos.\nB&W Modes"), tr("Misc Menu"), tr("HOME")};
    for (int i = 0; i < menus.size(); ++i) {
        QPushButton *btn = new QPushButton(menus[i]);
        btn->setMinimumSize(90, 38);
        btn->setMaximumHeight(48);
        btn->setCursor(Qt::PointingHandCursor);
        btn->setAutoDefault(false);
        btn->setStyleSheet(
            "QPushButton { background-color: #bdc3c7; color: black;"
            "border: 2px solid #222; font-weight: bold; font-size: 9px; }"
            "QPushButton:hover { background-color: #d7dbde; }"
            "QPushButton:pressed { background-color: #8f9699; }");
        int pageIdx = i;
        connect(btn, &QPushButton::clicked, this, [this, pageIdx]() {
            onMenuButtonClicked(pageIdx);
        });
        menuLayout->addWidget(btn);
        m_menuButtons.append(btn);
    }
    screenLayout->addLayout(menuLayout);

    m_menuStack->addWidget(m_mainPage); // index 0: 主页
    leftLayout->addWidget(m_menuStack, 3);
}

void MainWindow::buildBottomButtons(QVBoxLayout *leftLayout)
{
    QHBoxLayout *hwBottom = new QHBoxLayout();

    // 左侧圆形按钮
    struct BtnDef { QString text; void (MainWindow::*slot)(); };
    QList<BtnDef> leftBtns = {
        {tr("Cancel\nSHD"), &MainWindow::onCancelShutdownClicked},
        {tr("Cancel\nSLD"), &MainWindow::onCancelSlowdownClicked},
        {tr("Cancel\nLimits"), &MainWindow::onCancelLimitsClicked}
    };
    for (const auto &bd : leftBtns) {
        QPushButton *btn = new QPushButton(bd.text);
        btn->setFixedSize(60, 60);
        btn->setCursor(Qt::PointingHandCursor);
        btn->setAutoDefault(false);
        btn->setStyleSheet(
            "QPushButton { background-color: #222; color: white;"
            "border-radius: 30px; border: 3px solid #111; font-size: 10px; }"
            "QPushButton:hover { background-color: #333; }"
            "QPushButton:pressed { background-color: #555; }");
        connect(btn, &QPushButton::clicked, this, bd.slot);
        hwBottom->addWidget(btn);
    }

    hwBottom->addStretch();

    // 徽标
    QLabel *logo = new QLabel("JR\nCrest");
    logo->setFixedSize(80, 80);
    logo->setStyleSheet(
        "background-color: transparent; border: 4px double #555;"
        "border-radius: 40px; color: #333; font-size: 18px; font-weight: bold;");
    logo->setAlignment(Qt::AlignCenter);
    hwBottom->addWidget(logo);

    hwBottom->addStretch();

    // 右侧圆形按钮
    QList<BtnDef> rightBtns = {
        {tr("In\ncommand"), &MainWindow::onInCommandClicked},
        {tr("Sound\noff"), &MainWindow::onSoundOffClicked},
        {tr("Alarm\nackn."), &MainWindow::onAlarmAcknClicked}
    };
    for (const auto &bd : rightBtns) {
        QPushButton *btn = new QPushButton(bd.text);
        btn->setFixedSize(60, 60);
        btn->setCursor(Qt::PointingHandCursor);
        btn->setAutoDefault(false);
        btn->setStyleSheet(
            "QPushButton { background-color: #222; color: white;"
            "border-radius: 30px; border: 3px solid #111; font-size: 10px; }"
            "QPushButton:hover { background-color: #333; }"
            "QPushButton:pressed { background-color: #555; }");
        connect(btn, &QPushButton::clicked, this, bd.slot);
        hwBottom->addWidget(btn);
    }

    leftLayout->addLayout(hwBottom, 1);
}

void MainWindow::buildLtuPanel(QHBoxLayout *mainLayout)
{
    QWidget *ltuPanel = new QWidget();
    ltuPanel->setStyleSheet(
        "background-color: #6c7378; border: 2px solid #444; border-radius: 5px;");
    ltuPanel->setMinimumWidth(230);
    ltuPanel->setMaximumWidth(300);
    QVBoxLayout *ltuLayout = new QVBoxLayout(ltuPanel);
    ltuLayout->setContentsMargins(10, 12, 10, 12);
    ltuLayout->setSpacing(6);

    QLabel *ltuTitle = new QLabel(tr("LTU"));
    ltuTitle->setAlignment(Qt::AlignHCenter);
    ltuTitle->setStyleSheet(
        "border:none; color: black; font-weight: bold; font-size: 16px;");
    ltuLayout->addWidget(ltuTitle);

    // LTU 推杆
    m_ltuSlider = new LTULever(-120, 120);
    m_ltuSlider->setMinimumSize(130, 240);
    m_ltuSlider->setValue(0);
    ltuLayout->addWidget(m_ltuSlider, 1, Qt::AlignHCenter);

    // 控制权按钮和副车钟按钮
    QGridLayout *ltuBtnsLayout = new QGridLayout();
    ltuBtnsLayout->setHorizontalSpacing(8);
    ltuBtnsLayout->setVerticalSpacing(8);

    m_btnBridge = new QPushButton(tr("Bridge"));
    m_btnEcr = new QPushButton(tr("ECR"));
    m_btnLocal = new QPushButton(tr("Local"));

    QList<QPushButton*> ctrlBtns = {m_btnBridge, m_btnEcr, m_btnLocal};
    for (auto *btn : ctrlBtns) {
        btn->setMinimumSize(48, 48);
        btn->setMaximumSize(62, 62);
        btn->setCursor(Qt::PointingHandCursor);
        btn->setAutoDefault(false);
        btn->setStyleSheet(
            "QPushButton { background-color: #222; color: white;"
            "border-radius: 25px; border: 2px solid #111; font-size: 10px; }"
            "QPushButton:hover { background-color: #333; }");
    }

    ltuBtnsLayout->addWidget(m_btnBridge, 0, 0);
    ltuBtnsLayout->addWidget(m_btnEcr, 1, 0);
    ltuBtnsLayout->addWidget(m_btnLocal, 2, 0);

    connect(m_btnBridge, &QPushButton::clicked, this, &MainWindow::onBridgeBtnClicked);
    connect(m_btnEcr, &QPushButton::clicked, this, &MainWindow::onEcrBtnClicked);
    connect(m_btnLocal, &QPushButton::clicked, this, &MainWindow::onLocalBtnClicked);

    // 副车钟按钮
    m_btnAuxAtSea = new QPushButton(tr("At Sea"));
    m_btnAuxStandBy = new QPushButton(tr("Stand by"));
    m_btnAuxFwe = new QPushButton(tr("FWE"));

    QList<QPushButton*> auxBtns = {m_btnAuxAtSea, m_btnAuxStandBy, m_btnAuxFwe};
    for (auto *btn : auxBtns) {
        btn->setMinimumSize(52, 52);
        btn->setMaximumSize(62, 62);
        btn->setCursor(Qt::PointingHandCursor);
        btn->setAutoDefault(false);
        btn->setStyleSheet(
            "QPushButton { background-color: #222; color: white;"
            "border-radius: 25px; border: 2px solid #111; font-size: 9px; font-weight: bold; }"
            "QPushButton:hover { background-color: #333; }");
    }

    connect(m_btnAuxAtSea, &QPushButton::clicked, this, &MainWindow::onAuxAtSeaClicked);
    connect(m_btnAuxStandBy, &QPushButton::clicked, this, &MainWindow::onAuxStandByClicked);
    connect(m_btnAuxFwe, &QPushButton::clicked, this, &MainWindow::onAuxFweClicked);

    ltuBtnsLayout->addWidget(m_btnAuxAtSea, 0, 1);
    ltuBtnsLayout->addWidget(m_btnAuxStandBy, 1, 1);
    ltuBtnsLayout->addWidget(m_btnAuxFwe, 2, 1);

    // 错向报警指示灯
    m_lblWrongWay = new QLabel(tr("WRONG WAY"));
    m_lblWrongWay->setAlignment(Qt::AlignCenter);
    m_lblWrongWay->setStyleSheet(
        "background-color: #333; color: #555; border: 2px solid #555;"
        "border-radius: 4px; font-size: 8px; font-weight: bold; padding: 3px;");
    ltuBtnsLayout->addWidget(m_lblWrongWay, 0, 2, 1, 1);

    // 紧急停车按钮
    QPushButton *btnEmg = new QPushButton(tr("Emergency\nStop"));
    btnEmg->setFixedSize(70, 70);
    btnEmg->setCursor(Qt::PointingHandCursor);
    btnEmg->setAutoDefault(false);
    btnEmg->setStyleSheet(
        "QPushButton { background-color: #a00; color: white;"
        "border: 4px solid #fff; border-radius: 5px;"
        "font-weight: bold; font-size: 10px; }"
        "QPushButton:hover { background-color: #c22; }"
        "QPushButton:pressed { background-color: #800; }");
    connect(btnEmg, &QPushButton::clicked, this, &MainWindow::onEmergencyStopClicked);
    ltuBtnsLayout->addWidget(btnEmg, 1, 2, 2, 1);

    ltuLayout->addLayout(ltuBtnsLayout);

    mainLayout->addWidget(ltuPanel, 1);
}

// ============================================================
// 菜单页面创建
// ============================================================
void MainWindow::createMenuPages()
{
    // 菜单页面添加到 QStackedWidget（index 1-4）
    m_alarmPage = new AcpAlarmPage(m_dataModel);
    connect(m_alarmPage, &AcpAlarmPage::returnHomeRequested, this, &MainWindow::onReturnHomeClicked);
    m_menuStack->addWidget(m_alarmPage);     // 1: Alarms

    m_limiterPage = new AcpLimiterPage(m_dataModel);
    connect(m_limiterPage, &AcpLimiterPage::returnHomeRequested, this, &MainWindow::onReturnHomeClicked);
    m_menuStack->addWidget(m_limiterPage);    // 2: Limiters

    m_controlPage = new AcpControlPage(m_dataModel);
    connect(m_controlPage, &AcpControlPage::requestControlChange, this, [this](ControlPosition pos) {
        m_controller->requestControlChange(static_cast<int>(pos));
    });
    connect(m_controlPage, &AcpControlPage::returnHomeRequested, this, &MainWindow::onReturnHomeClicked);
    m_menuStack->addWidget(m_controlPage);    // 3: Control Pos

    m_miscPage = new AcpMiscPage(m_controller);
    connect(m_miscPage, &AcpMiscPage::returnHomeRequested, this, &MainWindow::onReturnHomeClicked);
    m_menuStack->addWidget(m_miscPage);       // 4: Misc Menu
}

void MainWindow::onMenuButtonClicked(int pageIndex)
{
    if (pageIndex == 4) {
        // HOME 按钮 -> 返回主页
        m_menuStack->setCurrentIndex(0);
        m_isHomePage = true;
        for (int i = 0; i < m_menuButtons.size() - 1; ++i) {
            m_menuButtons[i]->setStyleSheet(
                "QPushButton { background-color: #bdc3c7; color: black;"
                "border: 2px solid #222; font-weight: bold; font-size: 9px; }"
                "QPushButton:hover { background-color: #d7dbde; }");
        }
    } else {
        m_menuStack->setCurrentIndex(pageIndex + 1);
        m_isHomePage = false;
        for (int i = 0; i < m_menuButtons.size() - 1; ++i) {
            if (i == pageIndex) {
                m_menuButtons[i]->setStyleSheet(
                    "QPushButton { background-color: #4CAF50; color: white;"
                    "border: 2px solid #2E7D32; font-weight: bold; font-size: 9px; }");
            } else {
                m_menuButtons[i]->setStyleSheet(
                    "QPushButton { background-color: #bdc3c7; color: black;"
                    "border: 2px solid #222; font-weight: bold; font-size: 9px; }"
                    "QPushButton:hover { background-color: #d7dbde; }");
            }
        }
    }
    m_currentMenuPage = pageIndex;
}

void MainWindow::onReturnHomeClicked()
{
    onMenuButtonClicked(4);
}

// ============================================================
// 后端连接
// ============================================================
void MainWindow::connectBackend()
{
    // 数据模型 -> UI
    connect(m_dataModel, &EngineDataModel::rpmChanged, this, &MainWindow::onRpmChanged);
    connect(m_dataModel, &EngineDataModel::leverPositionChanged, this, &MainWindow::onLeverPositionChanged);
    connect(m_dataModel, &EngineDataModel::fuelIndexChanged, this, &MainWindow::onFuelIndexChanged);
    connect(m_dataModel, &EngineDataModel::airPressureChanged, this, &MainWindow::onAirPressureChanged);
    connect(m_dataModel, &EngineDataModel::controlPositionChanged, this, &MainWindow::onControlPositionChanged);
    connect(m_dataModel, &EngineDataModel::auxStateChanged, this, &MainWindow::onAuxStateChanged);
    connect(m_dataModel, &EngineDataModel::gearChanged, this, &MainWindow::onGearChanged);
    connect(m_dataModel, &EngineDataModel::systemFlagsChanged, this, &MainWindow::onSystemFlagsChanged);
    connect(m_dataModel, &EngineDataModel::alarmListChanged, this, &MainWindow::onAlarmListChanged);

    // LTU 推杆 -> 后端
    connect(m_ltuSlider, &LTULever::valueChanged, this, &MainWindow::onLeverDragged);
    connect(m_ltuSlider, &LTULever::valueChangeFinished, this, &MainWindow::onLeverChangeFinished);
    connect(m_ltuSlider, &LTULever::gearChanged, m_dataModel, &EngineDataModel::setCurrentGear);

    // 蜂鸣器
    connect(m_alarmMgr, &AlarmManager::buzzerActiveChanged, this, [this](bool active) {
        m_buzzerActive = active;
        onAlarmListChanged();
    });

    // 状态栏闪烁
    m_statusFlashTimer = new QTimer(this);
    connect(m_statusFlashTimer, &QTimer::timeout, this, [this]() {
        static bool toggle = false;
        toggle = !toggle;
        if (m_lblAtSea) {
            m_lblAtSea->setStyleSheet(
                QString("background-color: %1; color: black; border: 1px solid #111; padding: 6px;")
                .arg(toggle ? "#ff6b6b" : "#aeb5b9"));
        }
    });

    // 蜂鸣器闪烁
    m_buzzerFlashTimer = new QTimer(this);
    connect(m_buzzerFlashTimer, &QTimer::timeout, this, [this]() {
        static bool buzzToggle = false;
        buzzToggle = !buzzToggle;
        m_lblBuzzerIndicator->setStyleSheet(
            QString("background-color: %1; border:1px solid #555; border-radius:12px;")
            .arg(buzzToggle ? "#ff0" : "#333"));
    });

    // 控制权请求确认
    connect(m_controller, &BridgeController::transferRequested,
            this, &MainWindow::onTransferRequested);
}

// ============================================================
// 后端 -> UI 更新
// ============================================================
void MainWindow::onRpmChanged(int current, int setpoint)
{
    m_gaugeRpm->setValue(current);
    m_barSetp->setValue(setpoint);
}

void MainWindow::onLeverPositionChanged(int pos)
{
    m_barLever->setValue(pos);
    // 只在非驾驶台控制时同步推杆
    if (m_dataModel->currentControl() != CONTROL_BRIDGE) {
        m_ltuSlider->setValue(pos);
    }
}

void MainWindow::onFuelIndexChanged(int idx)
{
    m_gaugeFuel->setValue(idx);
}

void MainWindow::onAirPressureChanged(int bar)
{
    m_gaugeAir->setValue(bar);
}

void MainWindow::onControlPositionChanged(ControlPosition pos)
{
    Q_UNUSED(pos)
    updateTopBarStatus();
    updateControlButtons();
    updateLeverControl();

    switch (pos) {
    case CONTROL_BRIDGE:
        m_lblBridge->setText(tr("Bridge"));
        m_lblBridge->setStyleSheet("background-color: #4CAF50; color: white; border: 1px solid #111; padding: 6px;");
        break;
    case CONTROL_ECR:
        m_lblBridge->setText(tr("ECR Active"));
        m_lblBridge->setStyleSheet("background-color: #FF9800; color: white; border: 1px solid #111; padding: 6px;");
        break;
    case CONTROL_LOCAL:
        m_lblBridge->setText(tr("Local"));
        m_lblBridge->setStyleSheet("background-color: #9E9E9E; color: white; border: 1px solid #111; padding: 6px;");
        break;
    }
}

void MainWindow::onAuxStateChanged(AuxTelegraphState state)
{
    updateAuxButtons();

    switch (state) {
    case AUX_NAV: m_lblAtSea->setText(tr("At Sea")); break;
    case AUX_SBE: m_lblAtSea->setText(tr("Stand by")); break;
    case AUX_FWE: m_lblAtSea->setText(tr("FWE")); break;
    }
}

void MainWindow::onGearChanged(TelegraphGear gear)
{
    m_ltuSlider->setGear(gear);
    m_ltuSlider->setValue(gearNominalRpm(gear));

    if (gear == TG_STOP) {
        m_gaugeRpm->setStatus(tr("Stop"));
    } else {
        m_gaugeRpm->setStatus(gearDirection(gear) > 0 ? tr("Ahead") : tr("Astern"));
    }
}

void MainWindow::onSystemFlagsChanged()
{
    auto flags = m_dataModel->systemFlags();

    m_lblAtSea->setStyleSheet(
        QString("background-color: %1; color: %2; border: 1px solid #111; padding: 6px;")
        .arg(flags.atSea ? "#4CAF50" : "#555")
        .arg(flags.atSea ? "white" : "#999"));

    m_lblEngReady->setStyleSheet(
        QString("background-color: %1; color: %2; border: 1px solid #111; padding: 6px;")
        .arg(flags.engineReady ? "#4CAF50" : "#555")
        .arg(flags.engineReady ? "white" : "#999"));

    m_lblSysReady->setStyleSheet(
        QString("background-color: %1; color: %2; border: 1px solid #111; padding: 6px;")
        .arg(flags.systemReady ? "#4CAF50" : "#555")
        .arg(flags.systemReady ? "white" : "#999"));

    // 紧急停车
    if (flags.emergencyStop) {
        m_lblBridge->setText(tr("EM STOP"));
        m_lblBridge->setStyleSheet("background-color: #f00; color: white; border: 1px solid #111; padding: 6px;");
        m_statusFlashTimer->start(500);
    } else {
        m_statusFlashTimer->stop();
    }

    // 启动闭锁
    if (flags.startLocked) {
        m_lblEngReady->setText(tr("Start Locked"));
        m_lblEngReady->setStyleSheet("background-color: #FF9800; color: white; border: 1px solid #111; padding: 6px;");
    }

    // 错向报警
    m_lblWrongWay->setStyleSheet(
        QString("background-color: %1; color: %2; border: 2px solid %3;"
                "border-radius: 4px; font-size: 8px; font-weight: bold; padding: 3px;")
        .arg(flags.wrongWay ? "#ff0000" : "#333")
        .arg(flags.wrongWay ? "white" : "#555")
        .arg(flags.wrongWay ? "#ff0000" : "#555"));
}

void MainWindow::onAlarmListChanged()
{
    auto alarms = m_dataModel->activeAlarms();
    int count = alarms.size();

    if (count > 0) {
        AlarmType highestType = ALARM_NONE;
        for (const auto &a : alarms) {
            if (a.type > highestType) highestType = a.type;
        }

        m_lblAlarmCount->setText(
            tr("ALARMS: %1  |  %2")
            .arg(count)
            .arg(highestType == ALARM_SHUT_DOWN ? tr("SHUT DOWN") :
                 highestType == ALARM_SLOW_DOWN ? tr("SLOW DOWN") : tr("WARNING")));

        QString bgColor = (highestType == ALARM_SHUT_DOWN) ? "#f00" :
                          (highestType == ALARM_SLOW_DOWN) ? "#ff6600" : "#ff0";
        m_lblAlarmCount->setStyleSheet(
            QString("background-color: %1; color: black; border:1px solid #555; padding: 3px 10px;")
            .arg(bgColor));
    } else {
        m_lblAlarmCount->setText(tr("No Alarms"));
        m_lblAlarmCount->setStyleSheet(
            "background-color: #333; color: #0f0; border:1px solid #555; padding: 3px 10px;");
    }

    // 蜂鸣器
    if (m_buzzerActive && !m_buzzerFlashTimer->isActive()) {
        m_buzzerFlashTimer->start(300);
    } else if (!m_buzzerActive && m_buzzerFlashTimer->isActive()) {
        m_buzzerFlashTimer->stop();
        m_lblBuzzerIndicator->setStyleSheet(
            "background-color: #333; border:1px solid #555; border-radius:12px;");
    }
}

// ============================================================
// UI 操作 -> 后端
// ============================================================
void MainWindow::onLeverDragged(int value)
{
    if (m_dataModel->currentControl() != CONTROL_BRIDGE) {
        m_barLever->setValue(value);
        return;
    }

    m_controller->updateLeverPosition(value);
}

void MainWindow::onLeverChangeFinished(int value)
{
    TelegraphGear gear = m_dataModel->currentGear();
    m_printer->logGearChange(m_dataModel->previousGear(), gear);
    Q_UNUSED(value)
}

void MainWindow::onBridgeBtnClicked()
{
    if (m_dataModel->currentControl() == CONTROL_BRIDGE) return;
    m_controller->requestControlChange(static_cast<int>(CONTROL_BRIDGE));
}

void MainWindow::onEcrBtnClicked()
{
    if (m_dataModel->currentControl() == CONTROL_ECR) return;
    m_controller->requestControlChange(static_cast<int>(CONTROL_ECR));
}

void MainWindow::onLocalBtnClicked()
{
    if (m_dataModel->currentControl() == CONTROL_LOCAL) return;
    m_controller->requestControlChange(static_cast<int>(CONTROL_LOCAL));
}

void MainWindow::onEmergencyStopClicked()
{
    auto flags = m_dataModel->systemFlags();
    if (flags.emergencyStop) {
        QMessageBox::StandardButton reply = QMessageBox::question(
            this, tr("Emergency Stop Reset"),
            tr("Reset emergency stop?\n(Ensure handle is at Stop position)"),
            QMessageBox::Yes | QMessageBox::No, QMessageBox::No);
        if (reply == QMessageBox::Yes) {
            m_controller->resetEmergencyStop();
            m_printer->logEmergencyStop(false);
        }
    } else {
        QMessageBox::StandardButton reply = QMessageBox::critical(
            this, tr("Emergency Stop"),
            tr("ACTIVATE EMERGENCY STOP?\nThis will immediately cut fuel supply!"),
            QMessageBox::Yes | QMessageBox::No, QMessageBox::No);
        if (reply == QMessageBox::Yes) {
            m_controller->emergencyStop();
            m_printer->logEmergencyStop(true);
        }
    }
}

void MainWindow::onCancelShutdownClicked()
{
    m_controller->cancelShutdown();
}

void MainWindow::onCancelSlowdownClicked()
{
    m_controller->cancelSlowdown();
}

void MainWindow::onCancelLimitsClicked()
{
    m_controller->cancelShutdown();
}

void MainWindow::onInCommandClicked()
{
    m_controller->requestControlChange(static_cast<int>(CONTROL_BRIDGE));
}

void MainWindow::onSoundOffClicked()
{
    m_buzzerFlashTimer->stop();
    m_lblBuzzerIndicator->setStyleSheet(
        "background-color: #333; border:1px solid #555; border-radius:12px;");
}

void MainWindow::onAlarmAcknClicked()
{
    m_controller->acknowledgeAlarms();
}

// ============================================================
// 副车钟按钮
// ============================================================
void MainWindow::onAuxAtSeaClicked()
{
    m_dataModel->setAuxState(AUX_NAV);
    m_printer->logAuxTelegraph(AUX_NAV);
    updateAuxButtons();
}

void MainWindow::onAuxStandByClicked()
{
    m_dataModel->setAuxState(AUX_SBE);
    m_printer->logAuxTelegraph(AUX_SBE);
    updateAuxButtons();
}

void MainWindow::onAuxFweClicked()
{
    m_dataModel->setAuxState(AUX_FWE);
    m_printer->logAuxTelegraph(AUX_FWE);
    updateAuxButtons();
}

// ============================================================
// 辅助函数
// ============================================================
void MainWindow::updateTopBarStatus()
{
    // 由 onSystemFlagsChanged 和 onControlPositionChanged 处理
}

void MainWindow::updateSwitchDisplay()
{
    m_lblLocalSwitch->setText(tr("Local: ") + (m_localSwitch == LOCAL_SWITCH_LOCAL ? tr("Local") : tr("Remote")));
    m_lblEcrSwitch->setText(tr("ECR: ") + (m_ecrSwitch == ECR_SWITCH_ECR ? tr("ECR") : tr("BR")));

    QString localColor = (m_localSwitch == LOCAL_SWITCH_LOCAL) ? "#FF9800" : "#4CAF50";
    QString ecrColor = (m_ecrSwitch == ECR_SWITCH_ECR) ? "#FF9800" : "#4CAF50";

    m_lblLocalSwitch->setStyleSheet(
        QString("background-color: %1; color: white; border: 1px solid #111; padding: 6px;")
        .arg(localColor));
    m_lblEcrSwitch->setStyleSheet(
        QString("background-color: %1; color: white; border: 1px solid #111; padding: 6px;")
        .arg(ecrColor));
}

void MainWindow::updateControlButtons()
{
    ControlPosition current = m_dataModel->currentControl();

    auto highlightBtn = [](QPushButton *btn, bool active) {
        if (active) {
            btn->setStyleSheet(
                "QPushButton { background-color: #4CAF50; color: white;"
                "border-radius: 25px; border: 3px solid #2E7D32; font-size: 10px; }"
                "QPushButton:hover { background-color: #66BB6A; }");
        } else {
            btn->setStyleSheet(
                "QPushButton { background-color: #222; color: white;"
                "border-radius: 25px; border: 2px solid #111; font-size: 10px; }"
                "QPushButton:hover { background-color: #333; }");
        }
    };

    highlightBtn(m_btnBridge, current == CONTROL_BRIDGE);
    highlightBtn(m_btnEcr, current == CONTROL_ECR);
    highlightBtn(m_btnLocal, current == CONTROL_LOCAL);
}

void MainWindow::updateAuxButtons()
{
    AuxTelegraphState current = m_dataModel->auxState();

    auto highlightAux = [](QPushButton *btn, bool active) {
        if (active) {
            btn->setStyleSheet(
                "QPushButton { background-color: #4CAF50; color: white;"
                "border-radius: 25px; border: 3px solid #2E7D32; font-size: 9px; font-weight: bold; }"
                "QPushButton:hover { background-color: #66BB6A; }");
        } else {
            btn->setStyleSheet(
                "QPushButton { background-color: #222; color: white;"
                "border-radius: 25px; border: 2px solid #111; font-size: 9px; font-weight: bold; }"
                "QPushButton:hover { background-color: #333; }");
        }
    };

    highlightAux(m_btnAuxAtSea, current == AUX_NAV);
    highlightAux(m_btnAuxStandBy, current == AUX_SBE);
    highlightAux(m_btnAuxFwe, current == AUX_FWE);
}

void MainWindow::updateLeverControl()
{
    bool isBridge = (m_dataModel->currentControl() == CONTROL_BRIDGE);
    m_ltuSlider->setEnabledEx(isBridge);

    if (!isBridge) {
        m_ltuSlider->setToolTip(tr("Telegraph only — not in Bridge control"));
    } else {
        m_ltuSlider->setToolTip(tr("Bridge control active"));
    }
}

// ============================================================
// 控制权请求确认
// ============================================================
void MainWindow::onTransferRequested(int from, int to)
{
    m_pendingTransferFrom = static_cast<ControlPosition>(from);
    m_pendingTransferTo = static_cast<ControlPosition>(to);
    m_transferCountdown = 5;

    QString fromName;
    switch (static_cast<ControlPosition>(from)) {
    case CONTROL_BRIDGE: fromName = tr("Bridge"); break;
    case CONTROL_ECR: fromName = tr("ECR"); break;
    case CONTROL_LOCAL: fromName = tr("Local"); break;
    }

    QString toName;
    switch (static_cast<ControlPosition>(to)) {
    case CONTROL_BRIDGE: toName = tr("Bridge"); break;
    case CONTROL_ECR: toName = tr("ECR"); break;
    case CONTROL_LOCAL: toName = tr("Local"); break;
    }

    m_transferRequestLabel->setText(
        tr("Control Transfer Request\n\n%1 requests control\nTransfer to %2?\n\nTimeout: %3s")
        .arg(fromName).arg(toName).arg(m_transferCountdown));

    m_transferRequestWidget->setVisible(true);
    m_transferCountdownTimer->start(1000);
    m_transferFlashTimer->start(300);
}

void MainWindow::onConfirmTransferClicked()
{
    m_transferCountdownTimer->stop();
    m_transferFlashTimer->stop();
    resetTransferButtonsStyle();
    m_transferRequestWidget->setVisible(false);
    m_controller->confirmControlTransfer(static_cast<int>(m_pendingTransferTo));
}

void MainWindow::onRejectTransferClicked()
{
    m_transferCountdownTimer->stop();
    m_transferFlashTimer->stop();
    resetTransferButtonsStyle();
    m_transferRequestWidget->setVisible(false);
    m_controller->rejectControlTransfer(static_cast<int>(m_pendingTransferTo));
}

void MainWindow::onTransferCountdownTick()
{
    m_transferCountdown--;
    if (m_transferCountdown <= 0) {
        hideTransferRequest();
    } else {
        QString fromName;
        switch (m_pendingTransferFrom) {
        case CONTROL_BRIDGE: fromName = tr("Bridge"); break;
        case CONTROL_ECR: fromName = tr("ECR"); break;
        case CONTROL_LOCAL: fromName = tr("Local"); break;
        }

        QString toName;
        switch (m_pendingTransferTo) {
        case CONTROL_BRIDGE: toName = tr("Bridge"); break;
        case CONTROL_ECR: toName = tr("ECR"); break;
        case CONTROL_LOCAL: toName = tr("Local"); break;
        }

        m_transferRequestLabel->setText(
            tr("Control Transfer Request\n\n%1 requests control\nTransfer to %2?\n\nTimeout: %3s")
            .arg(fromName).arg(toName).arg(m_transferCountdown));
    }
}

void MainWindow::hideTransferRequest()
{
    m_transferCountdownTimer->stop();
    m_transferFlashTimer->stop();
    resetTransferButtonsStyle();
    m_transferRequestWidget->setVisible(false);
}

void MainWindow::onTransferFlashTick()
{
    static bool toggle = false;
    toggle = !toggle;

    if (toggle) {
        m_btnConfirmTransfer->setStyleSheet(
            "QPushButton { background-color: #FFEB3B; color: black; border: none; "
            "border-radius: 6px; padding: 8px 20px; font-weight: bold; font-size: 12px; "
            "box-shadow: 0 0 15px #FFEB3B; }");
        m_btnRejectTransfer->setStyleSheet(
            "QPushButton { background-color: #FF9800; color: white; border: none; "
            "border-radius: 6px; padding: 8px 20px; font-weight: bold; font-size: 12px; "
            "box-shadow: 0 0 15px #FF9800; }");
        m_transferRequestWidget->setStyleSheet(
            "background-color: #ff5722; border: 3px solid #bf360c; border-radius: 10px;"
            "padding: 8px; box-shadow: 0 0 20px #ff5722;");
    } else {
        resetTransferButtonsStyle();
        m_transferRequestWidget->setStyleSheet(
            "background-color: #ff5722; border: 3px solid #bf360c; border-radius: 10px;"
            "padding: 8px;");
    }
}

void MainWindow::resetTransferButtonsStyle()
{
    m_btnConfirmTransfer->setStyleSheet(
        "QPushButton { background-color: #4CAF50; color: white; border: none; "
        "border-radius: 6px; padding: 8px 20px; font-weight: bold; font-size: 12px; }"
        "QPushButton:hover { background-color: #66BB6A; }"
        "QPushButton:pressed { background-color: #388E3C; }");

    m_btnRejectTransfer->setStyleSheet(
        "QPushButton { background-color: #f44336; color: white; border: none; "
        "border-radius: 6px; padding: 8px 20px; font-weight: bold; font-size: 12px; }"
        "QPushButton:hover { background-color: #ef5350; }"
        "QPushButton:pressed { background-color: #D32F2F; }");
}

void MainWindow::onSwitchStatesChanged(int local, int ecr)
{
    m_localSwitch = static_cast<LocalSwitchPosition>(local);
    m_ecrSwitch = static_cast<EcrSwitchPosition>(ecr);
    updateSwitchDisplay();
}
