#include "mainwindow.h"
#include "src/core/local_controller.h"
#include "src/core/engine_data.h"
#include "src/ui/local_main_page.h"
#include "src/ui/local_control_page.h"

#include <QHBoxLayout>
#include <QVBoxLayout>
#include <QMessageBox>

// ============================================================
// 构造函数
// ============================================================
MainWindow::MainWindow(LocalController *controller, QWidget *parent)
    : QMainWindow(parent)
    , m_controller(controller)
    , m_dataModel(controller->dataModel())
{
    setupUi();
    createPages();
    connectBackend();

    // 初始化显示
    updateTopBar();
}

MainWindow::~MainWindow() {}

// ============================================================
// UI 构建
// ============================================================
void MainWindow::setupUi()
{
    resize(800, 600);
    setWindowTitle(tr("ACC20 机旁DPU — Local Control Unit (MEI)"));

    QWidget *central = new QWidget(this);
    central->setStyleSheet("background-color: #838a90;");
    setCentralWidget(central);

    QVBoxLayout *mainLayout = new QVBoxLayout(central);
    mainLayout->setContentsMargins(10, 10, 10, 10);
    mainLayout->setSpacing(8);

    buildTopBar(mainLayout);
    buildMenuButtons(mainLayout);
}

void MainWindow::buildTopBar(QVBoxLayout *mainLayout)
{
    QHBoxLayout *topBar = new QHBoxLayout();
    topBar->setSpacing(8);

    // 节点名称
    m_lblNodeName = new QLabel(tr("LOCAL DPU (MEI)"));
    m_lblNodeName->setStyleSheet(
        "background-color: #9E9E9E; color: white; border: 1px solid #111;"
        "padding: 6px; font-weight: bold; font-size: 10px;");
    m_lblNodeName->setAlignment(Qt::AlignCenter);
    topBar->addWidget(m_lblNodeName);

    // 控制位置
    m_lblControlPos = new QLabel(tr("机旁控制"));
    m_lblControlPos->setStyleSheet(
        "background-color: #9E9E9E; color: white; border: 1px solid #111;"
        "padding: 6px; font-weight: bold; font-size: 10px;");
    m_lblControlPos->setAlignment(Qt::AlignCenter);
    topBar->addWidget(m_lblControlPos);

    // 主机状态
    m_lblEngineState = new QLabel(tr("主机就绪"));
    m_lblEngineState->setStyleSheet(
        "background-color: #4CAF50; color: white; border: 1px solid #111;"
        "padding: 6px; font-weight: bold; font-size: 10px;");
    m_lblEngineState->setAlignment(Qt::AlignCenter);
    topBar->addWidget(m_lblEngineState);

    topBar->addStretch();

    // 报警计数
    m_lblAlarmCount = new QLabel(tr("无报警"));
    m_lblAlarmCount->setStyleSheet(
        "background-color: #333; color: #0f0; border: 1px solid #555;"
        "padding: 6px; font-weight: bold; font-size: 10px;");
    m_lblAlarmCount->setAlignment(Qt::AlignCenter);
    topBar->addWidget(m_lblAlarmCount);

    mainLayout->addLayout(topBar);
}

void MainWindow::buildMenuButtons(QVBoxLayout *mainLayout)
{
    QHBoxLayout *menuLayout = new QHBoxLayout();
    menuLayout->setSpacing(8);

    QStringList menus = {
        tr("主机状态\nStatus"), tr("机旁操纵\nControl"),
        tr("返回主页\nHOME")
    };

    for (int i = 0; i < menus.size(); ++i) {
        QPushButton *btn = new QPushButton(menus[i]);
        btn->setMinimumSize(120, 40);
        btn->setMaximumHeight(50);
        btn->setCursor(Qt::PointingHandCursor);
        btn->setAutoDefault(false);
        btn->setStyleSheet(
            "QPushButton { background-color: #bdc3c7; color: black;"
            "border: 2px solid #222; font-weight: bold; font-size: 10px; }"
            "QPushButton:hover { background-color: #d7dbde; }"
            "QPushButton:pressed { background-color: #8f9699; }");
        int pageIdx = i;
        connect(btn, &QPushButton::clicked, this, [this, pageIdx]() {
            onMenuButtonClicked(pageIdx);
        });
        menuLayout->addWidget(btn);
        m_menuButtons.append(btn);
    }

    mainLayout->addLayout(menuLayout);
}

// ============================================================
// 页面创建
// ============================================================
void MainWindow::createPages()
{
    m_pageStack = new QStackedWidget();
    m_pageStack->setStyleSheet(
        "background-color: #4b5861; border: 3px inset #333;");

    // 页面0: 主机状态
    m_mainPage = new LocalMainPage(m_dataModel);

    // 转换开关操作
    connect(m_mainPage, &LocalMainPage::setLocalSwitchPosition,
            this, [this](LocalSwitchPosition pos) {
        m_controller->setLocalSwitchPosition(pos);
    });
    connect(m_mainPage, &LocalMainPage::setEcrSwitchPosition,
            this, [this](EcrSwitchPosition pos) {
        m_controller->setEcrSwitchPosition(pos);
    });

    // 控制权操作
    connect(m_mainPage, &LocalMainPage::forceTakeControl,
            this, [this]() {
        m_controller->forceTakeControl();
    });
    connect(m_mainPage, &LocalMainPage::yieldControl,
            this, [this]() {
        m_controller->yieldControl();
    });

    m_pageStack->addWidget(m_mainPage);

    // 页面1: 机旁控制
    m_controlPage = new LocalControlPage(m_dataModel);
    connect(m_controlPage, &LocalControlPage::forceTakeControlRequested,
            this, [this]() { m_controller->forceTakeControl(); });
    connect(m_controlPage, &LocalControlPage::yieldToEcrRequested,
            this, [this]() { m_controller->yieldControlToEcr(); });
    connect(m_controlPage, &LocalControlPage::yieldToBridgeRequested,
            this, [this]() { m_controller->yieldControlToBridge(); });
    connect(m_controlPage, &LocalControlPage::startRequested,
            this, [this]() { m_controller->directStart(); });
    connect(m_controlPage, &LocalControlPage::stopRequested,
            this, [this]() { m_controller->directStop(); });
    connect(m_controlPage, &LocalControlPage::aheadRequested,
            this, [this]() { m_controller->directAhead(); });
    connect(m_controlPage, &LocalControlPage::asternRequested,
            this, [this]() { m_controller->directAstern(); });
    connect(m_controlPage, &LocalControlPage::emergencyStopRequested,
            this, [this]() {
        auto flags = m_dataModel->systemFlags();
        if (flags.emergencyStop) {
            m_controller->resetEmergencyStop();
        } else {
            m_controller->emergencyStop();
        }
    });
    connect(m_controlPage, &LocalControlPage::returnHomeRequested,
            this, &MainWindow::onReturnHomeClicked);
    m_pageStack->addWidget(m_controlPage);

    centralWidget()->layout()->addWidget(m_pageStack);
}

// ============================================================
// 后端连接
// ============================================================
void MainWindow::connectBackend()
{
    connect(m_dataModel, &EngineDataModel::controlPositionChanged,
            this, &MainWindow::onControlPositionChanged);
    connect(m_dataModel, &EngineDataModel::systemFlagsChanged,
            this, &MainWindow::onSystemFlagsChanged);
    connect(m_dataModel, &EngineDataModel::alarmListChanged,
            this, &MainWindow::onAlarmListChanged);

    // 状态栏闪烁定时器
    m_statusFlashTimer = new QTimer(this);
    connect(m_statusFlashTimer, &QTimer::timeout, this, [this]() {
        static bool toggle = false;
        toggle = !toggle;
        if (m_lblControlPos) {
            m_lblControlPos->setStyleSheet(
                QString("background-color: %1; color: white; border: 1px solid #111;"
                        "padding: 6px; font-weight: bold; font-size: 10px;")
                .arg(toggle ? "#ff6b6b" : "#9E9E9E"));
        }
    });
}

// ============================================================
// 数据更新
// ============================================================
void MainWindow::onControlPositionChanged(ControlPosition pos)
{
    Q_UNUSED(pos)
    updateTopBar();
}

void MainWindow::onSystemFlagsChanged()
{
    updateTopBar();

    auto flags = m_dataModel->systemFlags();

    if (flags.emergencyStop) {
        m_statusFlashTimer->start(500);
    } else {
        m_statusFlashTimer->stop();
    }
}

void MainWindow::onAlarmListChanged()
{
    auto alarms = m_dataModel->activeAlarms();
    int count = alarms.size();

    if (count > 0) {
        AlarmType highest = ALARM_NONE;
        for (const auto &a : alarms) {
            if (a.type > highest) highest = a.type;
        }

        QString text;
        QString bgColor;
        switch (highest) {
        case ALARM_SHUT_DOWN:
            text = tr("报警: %1 | 故障停车").arg(count);
            bgColor = "#f00";
            break;
        case ALARM_SLOW_DOWN:
            text = tr("报警: %1 | 故障降速").arg(count);
            bgColor = "#ff6600";
            break;
        default:
            text = tr("报警: %1 | 警告").arg(count);
            bgColor = "#ff0";
            break;
        }

        m_lblAlarmCount->setText(text);
        m_lblAlarmCount->setStyleSheet(
            QString("background-color: %1; color: black; border: 1px solid #555;"
                    "padding: 6px; font-weight: bold; font-size: 10px;").arg(bgColor));
    } else {
        m_lblAlarmCount->setText(tr("无报警"));
        m_lblAlarmCount->setStyleSheet(
            "background-color: #333; color: #0f0; border: 1px solid #555;"
            "padding: 6px; font-weight: bold; font-size: 10px;");
    }
}

// ============================================================
// 页面切换
// ============================================================
void MainWindow::onMenuButtonClicked(int pageIndex)
{
    if (pageIndex == 2) {
        // HOME 按钮
        m_pageStack->setCurrentIndex(0);
        for (int i = 0; i < m_menuButtons.size() - 1; ++i) {
            m_menuButtons[i]->setStyleSheet(
                "QPushButton { background-color: #bdc3c7; color: black;"
                "border: 2px solid #222; font-weight: bold; font-size: 10px; }"
                "QPushButton:hover { background-color: #d7dbde; }");
        }
    } else {
        m_pageStack->setCurrentIndex(pageIndex);
        for (int i = 0; i < m_menuButtons.size() - 1; ++i) {
            if (i == pageIndex) {
                m_menuButtons[i]->setStyleSheet(
                    "QPushButton { background-color: #4CAF50; color: white;"
                    "border: 2px solid #2E7D32; font-weight: bold; font-size: 10px; }");
            } else {
                m_menuButtons[i]->setStyleSheet(
                    "QPushButton { background-color: #bdc3c7; color: black;"
                    "border: 2px solid #222; font-weight: bold; font-size: 10px; }"
                    "QPushButton:hover { background-color: #d7dbde; }");
            }
        }
    }
}

void MainWindow::onReturnHomeClicked()
{
    onMenuButtonClicked(2);
}

// ============================================================
// 辅助更新
// ============================================================
void MainWindow::updateTopBar()
{
    ControlPosition ctrl = m_dataModel->currentControl();
    auto flags = m_dataModel->systemFlags();

    // 控制位置
    switch (ctrl) {
    case CONTROL_BRIDGE:
        m_lblControlPos->setText(tr("驾驶台控制"));
        m_lblControlPos->setStyleSheet(
            "background-color: #4CAF50; color: white; border: 1px solid #111;"
            "padding: 6px; font-weight: bold; font-size: 10px;");
        break;
    case CONTROL_ECR:
        m_lblControlPos->setText(tr("集控室控制"));
        m_lblControlPos->setStyleSheet(
            "background-color: #FF9800; color: white; border: 1px solid #111;"
            "padding: 6px; font-weight: bold; font-size: 10px;");
        break;
    case CONTROL_LOCAL:
        m_lblControlPos->setText(tr("机旁控制"));
        m_lblControlPos->setStyleSheet(
            "background-color: #9E9E9E; color: white; border: 1px solid #111;"
            "padding: 6px; font-weight: bold; font-size: 10px;");
        break;
    }

    // 主机状态
    if (flags.emergencyStop) {
        m_lblEngineState->setText(tr("紧急停车"));
        m_lblEngineState->setStyleSheet(
            "background-color: #f00; color: white; border: 1px solid #111;"
            "padding: 6px; font-weight: bold; font-size: 10px;");
    } else if (flags.engineReady && flags.systemReady) {
        m_lblEngineState->setText(tr("主机就绪"));
        m_lblEngineState->setStyleSheet(
            "background-color: #4CAF50; color: white; border: 1px solid #111;"
            "padding: 6px; font-weight: bold; font-size: 10px;");
    } else {
        m_lblEngineState->setText(tr("未就绪"));
        m_lblEngineState->setStyleSheet(
            "background-color: #555; color: #999; border: 1px solid #111;"
            "padding: 6px; font-weight: bold; font-size: 10px;");
    }
}
