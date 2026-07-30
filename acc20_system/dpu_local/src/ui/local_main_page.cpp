#include "local_main_page.h"
#include "src/core/engine_data.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QGridLayout>
#include <QGroupBox>

LocalMainPage::LocalMainPage(EngineDataModel *model, QWidget *parent)
    : QWidget(parent)
    , m_model(model)
    , m_localSwitch(LOCAL_SWITCH_LOCAL)
    , m_ecrSwitch(ECR_SWITCH_ECR)
    , m_transferCountdown(5)
    , m_pendingTransferFrom(CONTROL_LOCAL)
    , m_pendingTransferTo(CONTROL_LOCAL)
{
    setupUi();

    connect(m_model, &EngineDataModel::rpmChanged, this, &LocalMainPage::onRpmChanged);
    connect(m_model, &EngineDataModel::fuelIndexChanged, this, &LocalMainPage::onFuelIndexChanged);
    connect(m_model, &EngineDataModel::airPressureChanged, this, &LocalMainPage::onAirPressureChanged);
    connect(m_model, &EngineDataModel::gearChanged, this, &LocalMainPage::onGearChanged);
    connect(m_model, &EngineDataModel::controlPositionChanged, this, &LocalMainPage::onControlPositionChanged);
    connect(m_model, &EngineDataModel::systemFlagsChanged, this, &LocalMainPage::onSystemFlagsChanged);
    connect(m_model, &EngineDataModel::alarmListChanged, this, &LocalMainPage::onAlarmListChanged);

    updateDisplays();
    updateSwitchButtons();
}

void LocalMainPage::setupUi()
{
    setStyleSheet("background-color: #4b5861;");

    QVBoxLayout *mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(10, 10, 10, 10);
    mainLayout->setSpacing(10);

    QLabel *title = new QLabel(tr("机旁控制 — Local Control"));
    title->setStyleSheet("color: white; font-weight: bold; font-size: 14px; border: none;");
    title->setAlignment(Qt::AlignCenter);
    mainLayout->addWidget(title);

    // ===================== 主机状态区域 =====================
    QGroupBox *engineGroup = new QGroupBox(tr("主机状态"));
    engineGroup->setStyleSheet(
        "QGroupBox { color: white; font-weight: bold; border: 2px solid #666;"
        "border-radius: 5px; margin-top: 10px; padding-top: 15px; }"
        "QGroupBox::title { subcontrol-origin: margin; left: 10px; }");

    QGridLayout *engineGrid = new QGridLayout(engineGroup);
    engineGrid->setSpacing(8);

    QLabel *lblRpmTitle = new QLabel(tr("实际转速:"));
    lblRpmTitle->setStyleSheet("color: #aaa; font-size: 12px;");
    m_lblCurrentRpm = new QLabel("0 rpm");
    m_lblCurrentRpm->setStyleSheet("color: #0f0; font-size: 18px; font-weight: bold;");

    QLabel *lblSetpointTitle = new QLabel(tr("设定转速:"));
    lblSetpointTitle->setStyleSheet("color: #aaa; font-size: 12px;");
    m_lblSetpointRpm = new QLabel("0 rpm");
    m_lblSetpointRpm->setStyleSheet("color: #FFD700; font-size: 16px; font-weight: bold;");

    engineGrid->addWidget(lblRpmTitle, 0, 0);
    engineGrid->addWidget(m_lblCurrentRpm, 0, 1);
    engineGrid->addWidget(lblSetpointTitle, 1, 0);
    engineGrid->addWidget(m_lblSetpointRpm, 1, 1);

    QLabel *lblGearTitle = new QLabel(tr("车钟挡位:"));
    lblGearTitle->setStyleSheet("color: #aaa; font-size: 12px;");
    m_lblGear = new QLabel(tr("停车"));
    m_lblGear->setStyleSheet("color: white; font-size: 14px; font-weight: bold;");

    QLabel *lblDirTitle = new QLabel(tr("转向:"));
    lblDirTitle->setStyleSheet("color: #aaa; font-size: 12px;");
    m_lblDirection = new QLabel(tr("停车"));
    m_lblDirection->setStyleSheet("color: white; font-size: 14px; font-weight: bold;");

    engineGrid->addWidget(lblGearTitle, 2, 0);
    engineGrid->addWidget(m_lblGear, 2, 1);
    engineGrid->addWidget(lblDirTitle, 3, 0);
    engineGrid->addWidget(m_lblDirection, 3, 1);

    QLabel *lblFuelTitle = new QLabel(tr("燃油指数:"));
    lblFuelTitle->setStyleSheet("color: #aaa; font-size: 12px;");
    m_lblFuelIndex = new QLabel("0 %");
    m_lblFuelIndex->setStyleSheet("color: #0f0; font-size: 14px; font-weight: bold;");

    QLabel *lblAirTitle = new QLabel(tr("起动空气:"));
    lblAirTitle->setStyleSheet("color: #aaa; font-size: 12px;");
    m_lblAirPressure = new QLabel("30 bar");
    m_lblAirPressure->setStyleSheet("color: #0f0; font-size: 14px; font-weight: bold;");

    engineGrid->addWidget(lblFuelTitle, 4, 0);
    engineGrid->addWidget(m_lblFuelIndex, 4, 1);
    engineGrid->addWidget(lblAirTitle, 5, 0);
    engineGrid->addWidget(m_lblAirPressure, 5, 1);

    mainLayout->addWidget(engineGroup);

    // ===================== 系统状态区域 =====================
    QGroupBox *statusGroup = new QGroupBox(tr("系统状态"));
    statusGroup->setStyleSheet(
        "QGroupBox { color: white; font-weight: bold; border: 2px solid #666;"
        "border-radius: 5px; margin-top: 10px; padding-top: 15px; }"
        "QGroupBox::title { subcontrol-origin: margin; left: 10px; }");

    QGridLayout *statusGrid = new QGridLayout(statusGroup);
    statusGrid->setSpacing(8);

    m_lblEngineReady = new QLabel(tr("主机就绪"));
    m_lblSystemReady = new QLabel(tr("系统就绪"));
    m_lblControlPos = new QLabel(tr("机旁控制"));
    m_lblEmergencyStop = new QLabel(tr("紧急停车"));
    m_lblWrongWay = new QLabel(tr("错向"));
    m_lblAlarmCount = new QLabel(tr("无报警"));

    QList<QLabel*> statusLabels = {
        m_lblEngineReady, m_lblSystemReady, m_lblControlPos,
        m_lblEmergencyStop, m_lblWrongWay, m_lblAlarmCount
    };
    for (auto *lbl : statusLabels) {
        lbl->setAlignment(Qt::AlignCenter);
        lbl->setMinimumSize(100, 30);
        lbl->setStyleSheet(
            "background-color: #333; color: #555; border: 1px solid #555;"
            "border-radius: 4px; font-size: 10px; font-weight: bold;");
    }

    statusGrid->addWidget(m_lblEngineReady, 0, 0);
    statusGrid->addWidget(m_lblSystemReady, 0, 1);
    statusGrid->addWidget(m_lblControlPos, 1, 0);
    statusGrid->addWidget(m_lblEmergencyStop, 1, 1);
    statusGrid->addWidget(m_lblWrongWay, 2, 0);
    statusGrid->addWidget(m_lblAlarmCount, 2, 1);

    mainLayout->addWidget(statusGroup);

    // ===================== 转换开关区域 =====================
    QGroupBox *switchGroup = new QGroupBox(tr("转换开关"));
    switchGroup->setStyleSheet(
        "QGroupBox { color: white; font-weight: bold; border: 2px solid #666;"
        "border-radius: 5px; margin-top: 10px; padding-top: 15px; }"
        "QGroupBox::title { subcontrol-origin: margin; left: 10px; }");

    QVBoxLayout *switchLayout = new QVBoxLayout(switchGroup);
    switchLayout->setSpacing(6);

    QHBoxLayout *localSwitchLayout = new QHBoxLayout();
    m_lblLocalSwitchTitle = new QLabel(tr("机旁开关:"));
    m_lblLocalSwitchTitle->setStyleSheet("color: #aaa; font-size: 10px;");
    m_btnLocalSwitchLocal = new QPushButton(tr("Local"));
    m_btnLocalSwitchRemote = new QPushButton(tr("Remote"));

    QList<QPushButton*> localBtns = {m_btnLocalSwitchLocal, m_btnLocalSwitchRemote};
    for (auto *btn : localBtns) {
        btn->setMinimumSize(70, 32);
        btn->setCursor(Qt::PointingHandCursor);
        btn->setAutoDefault(false);
        btn->setStyleSheet(
            "QPushButton { background-color: #222; color: white;"
            "border: 2px solid #111; font-size: 11px; font-weight: bold; }"
            "QPushButton:hover { background-color: #333; }");
    }

    connect(m_btnLocalSwitchLocal, &QPushButton::clicked, this, &LocalMainPage::onLocalSwitchLocalClicked);
    connect(m_btnLocalSwitchRemote, &QPushButton::clicked, this, &LocalMainPage::onLocalSwitchRemoteClicked);

    localSwitchLayout->addWidget(m_lblLocalSwitchTitle);
    localSwitchLayout->addWidget(m_btnLocalSwitchLocal);
    localSwitchLayout->addWidget(m_btnLocalSwitchRemote);
    switchLayout->addLayout(localSwitchLayout);

    QHBoxLayout *ecrSwitchLayout = new QHBoxLayout();
    m_lblEcrSwitchTitle = new QLabel(tr("集控开关:"));
    m_lblEcrSwitchTitle->setStyleSheet("color: #aaa; font-size: 10px;");
    m_btnEcrSwitchEcr = new QPushButton(tr("ECR"));
    m_btnEcrSwitchBridge = new QPushButton(tr("BR"));

    QList<QPushButton*> ecrBtns = {m_btnEcrSwitchEcr, m_btnEcrSwitchBridge};
    for (auto *btn : ecrBtns) {
        btn->setMinimumSize(70, 32);
        btn->setCursor(Qt::PointingHandCursor);
        btn->setAutoDefault(false);
        btn->setStyleSheet(
            "QPushButton { background-color: #222; color: white;"
            "border: 2px solid #111; font-size: 11px; font-weight: bold; }"
            "QPushButton:hover { background-color: #333; }");
    }

    connect(m_btnEcrSwitchEcr, &QPushButton::clicked, this, &LocalMainPage::onEcrSwitchEcrClicked);
    connect(m_btnEcrSwitchBridge, &QPushButton::clicked, this, &LocalMainPage::onEcrSwitchBridgeClicked);

    ecrSwitchLayout->addWidget(m_lblEcrSwitchTitle);
    ecrSwitchLayout->addWidget(m_btnEcrSwitchEcr);
    ecrSwitchLayout->addWidget(m_btnEcrSwitchBridge);
    switchLayout->addLayout(ecrSwitchLayout);

    mainLayout->addWidget(switchGroup);

    // ===================== 控制权操作按钮 =====================
    QGroupBox *controlOpGroup = new QGroupBox(tr("控制权操作"));
    controlOpGroup->setStyleSheet(
        "QGroupBox { color: white; font-weight: bold; border: 2px solid #666;"
        "border-radius: 5px; margin-top: 10px; padding-top: 15px; }"
        "QGroupBox::title { subcontrol-origin: margin; left: 10px; }");

    QVBoxLayout *controlOpLayout = new QVBoxLayout(controlOpGroup);
    controlOpLayout->setSpacing(6);

    m_btnForceTakeControl = new QPushButton(tr("强制取得控制权"));
    m_btnForceTakeControl->setMinimumHeight(42);
    m_btnForceTakeControl->setCursor(Qt::PointingHandCursor);
    m_btnForceTakeControl->setAutoDefault(false);
    m_btnForceTakeControl->setStyleSheet(
        "QPushButton { background-color: #f44336; color: white;"
        "border: 3px solid #c62828; font-weight: bold; font-size: 13px; border-radius: 6px; }"
        "QPushButton:hover { background-color: #ef5350; }"
        "QPushButton:pressed { background-color: #d32f2f; }");
    connect(m_btnForceTakeControl, &QPushButton::clicked, this, &LocalMainPage::onForceTakeControlClicked);

    m_btnYieldControl = new QPushButton(tr("交出控制权"));
    m_btnYieldControl->setMinimumHeight(42);
    m_btnYieldControl->setCursor(Qt::PointingHandCursor);
    m_btnYieldControl->setAutoDefault(false);
    m_btnYieldControl->setStyleSheet(
        "QPushButton { background-color: #2196F3; color: white;"
        "border: 3px solid #1565C0; font-weight: bold; font-size: 13px; border-radius: 6px; }"
        "QPushButton:hover { background-color: #42A5F5; }"
        "QPushButton:pressed { background-color: #1976D2; }");
    connect(m_btnYieldControl, &QPushButton::clicked, this, &LocalMainPage::onYieldControlClicked);

    controlOpLayout->addWidget(m_btnForceTakeControl);
    controlOpLayout->addWidget(m_btnYieldControl);

    mainLayout->addWidget(controlOpGroup);

    // ===================== 控制权请求确认区域 =====================
    m_transferRequestWidget = new QWidget();
    m_transferRequestWidget->setStyleSheet(
        "background-color: #ff5722; border: 3px solid #bf360c; border-radius: 10px;"
        "padding: 8px;");
    QVBoxLayout *transferLayout = new QVBoxLayout(m_transferRequestWidget);
    transferLayout->setContentsMargins(12, 10, 12, 10);
    transferLayout->setSpacing(8);

    QLabel *transferTitle = new QLabel(tr("⚠ 控制权切换请求"));
    transferTitle->setStyleSheet("color: white; font-size: 14px; font-weight: bold;");
    transferTitle->setAlignment(Qt::AlignCenter);
    transferLayout->addWidget(transferTitle);

    m_transferRequestLabel = new QLabel();
    m_transferRequestLabel->setStyleSheet("color: white; font-size: 12px; font-weight: bold;");
    m_transferRequestLabel->setAlignment(Qt::AlignCenter);
    m_transferRequestLabel->setWordWrap(true);
    transferLayout->addWidget(m_transferRequestLabel);

    QHBoxLayout *transferBtnLayout = new QHBoxLayout();
    transferBtnLayout->setSpacing(10);

    m_btnConfirmTransfer = new QPushButton(tr("确认切换"));
    m_btnConfirmTransfer->setMinimumSize(80, 36);
    m_btnConfirmTransfer->setStyleSheet(
        "QPushButton { background-color: #4CAF50; color: white; border: none; "
        "border-radius: 6px; padding: 8px 16px; font-weight: bold; font-size: 12px; }"
        "QPushButton:hover { background-color: #66BB6A; }"
        "QPushButton:pressed { background-color: #388E3C; }");

    m_btnRejectTransfer = new QPushButton(tr("拒绝"));
    m_btnRejectTransfer->setMinimumSize(80, 36);
    m_btnRejectTransfer->setStyleSheet(
        "QPushButton { background-color: #f44336; color: white; border: none; "
        "border-radius: 6px; padding: 8px 16px; font-weight: bold; font-size: 12px; }"
        "QPushButton:hover { background-color: #ef5350; }"
        "QPushButton:pressed { background-color: #D32F2F; }");

    transferBtnLayout->addWidget(m_btnConfirmTransfer);
    transferBtnLayout->addWidget(m_btnRejectTransfer);
    transferLayout->addLayout(transferBtnLayout);

    m_transferRequestWidget->setVisible(false);
    mainLayout->addWidget(m_transferRequestWidget);

    m_transferCountdownTimer = new QTimer(this);
    connect(m_btnConfirmTransfer, &QPushButton::clicked, this, &LocalMainPage::onConfirmTransferClicked);
    connect(m_btnRejectTransfer, &QPushButton::clicked, this, &LocalMainPage::onRejectTransferClicked);
    connect(m_transferCountdownTimer, &QTimer::timeout, this, &LocalMainPage::onTransferCountdownTick);

    mainLayout->addStretch();
}

// ============================================================
// 数据更新
// ============================================================
void LocalMainPage::onRpmChanged(int current, int setpoint)
{
    m_lblCurrentRpm->setText(QString("%1 rpm").arg(current));
    m_lblSetpointRpm->setText(QString("%1 rpm").arg(setpoint));

    if (current > 0) {
        m_lblDirection->setText(tr("正车"));
        m_lblDirection->setStyleSheet("color: #4CAF50; font-size: 14px; font-weight: bold;");
    } else if (current < 0) {
        m_lblDirection->setText(tr("倒车"));
        m_lblDirection->setStyleSheet("color: #f44336; font-size: 14px; font-weight: bold;");
    } else {
        m_lblDirection->setText(tr("停车"));
        m_lblDirection->setStyleSheet("color: white; font-size: 14px; font-weight: bold;");
    }
}

void LocalMainPage::onFuelIndexChanged(int idx)
{
    m_lblFuelIndex->setText(QString("%1 %").arg(idx));
}

void LocalMainPage::onAirPressureChanged(int bar)
{
    m_lblAirPressure->setText(QString("%1 bar").arg(bar));
}

void LocalMainPage::onGearChanged(TelegraphGear gear)
{
    m_lblGear->setText(gearNameCN(gear));
}

void LocalMainPage::onControlPositionChanged(ControlPosition pos)
{
    switch (pos) {
    case CONTROL_BRIDGE:
        m_lblControlPos->setText(tr("驾驶台控制"));
        m_lblControlPos->setStyleSheet(
            "background-color: #4CAF50; color: white; border: 1px solid #555;"
            "border-radius: 4px; font-size: 10px; font-weight: bold;");
        break;
    case CONTROL_ECR:
        m_lblControlPos->setText(tr("集控室控制"));
        m_lblControlPos->setStyleSheet(
            "background-color: #FF9800; color: white; border: 1px solid #555;"
            "border-radius: 4px; font-size: 10px; font-weight: bold;");
        break;
    case CONTROL_LOCAL:
        m_lblControlPos->setText(tr("机旁控制"));
        m_lblControlPos->setStyleSheet(
            "background-color: #9E9E9E; color: white; border: 1px solid #555;"
            "border-radius: 4px; font-size: 10px; font-weight: bold;");
        break;
    }
}

void LocalMainPage::onSystemFlagsChanged()
{
    auto flags = m_model->systemFlags();

    m_lblEngineReady->setStyleSheet(
        QString("background-color: %1; color: %2; border: 1px solid #555;"
                "border-radius: 4px; font-size: 10px; font-weight: bold;")
        .arg(flags.engineReady ? "#4CAF50" : "#333")
        .arg(flags.engineReady ? "white" : "#555"));

    m_lblSystemReady->setStyleSheet(
        QString("background-color: %1; color: %2; border: 1px solid #555;"
                "border-radius: 4px; font-size: 10px; font-weight: bold;")
        .arg(flags.systemReady ? "#4CAF50" : "#333")
        .arg(flags.systemReady ? "white" : "#555"));

    m_lblEmergencyStop->setStyleSheet(
        QString("background-color: %1; color: %2; border: 1px solid #555;"
                "border-radius: 4px; font-size: 10px; font-weight: bold;")
        .arg(flags.emergencyStop ? "#ff0000" : "#333")
        .arg(flags.emergencyStop ? "white" : "#555"));

    m_lblWrongWay->setStyleSheet(
        QString("background-color: %1; color: %2; border: 1px solid #555;"
                "border-radius: 4px; font-size: 10px; font-weight: bold;")
        .arg(flags.wrongWay ? "#ff0000" : "#333")
        .arg(flags.wrongWay ? "white" : "#555"));
}

void LocalMainPage::onAlarmListChanged()
{
    int count = m_model->activeAlarmCount();
    if (count > 0) {
        m_lblAlarmCount->setText(tr("报警: %1").arg(count));
        m_lblAlarmCount->setStyleSheet(
            "background-color: #ff6600; color: black; border: 1px solid #555;"
            "border-radius: 4px; font-size: 10px; font-weight: bold;");
    } else {
        m_lblAlarmCount->setText(tr("无报警"));
        m_lblAlarmCount->setStyleSheet(
            "background-color: #333; color: #0f0; border: 1px solid #555;"
            "border-radius: 4px; font-size: 10px; font-weight: bold;");
    }
}

// ============================================================
// 转换开关操作
// ============================================================
void LocalMainPage::onLocalSwitchLocalClicked()
{
    if (m_localSwitch == LOCAL_SWITCH_LOCAL) return;
    m_localSwitch = LOCAL_SWITCH_LOCAL;
    updateSwitchButtons();
    emit setLocalSwitchPosition(LOCAL_SWITCH_LOCAL);
}

void LocalMainPage::onLocalSwitchRemoteClicked()
{
    if (m_localSwitch == LOCAL_SWITCH_REMOTE) return;
    m_localSwitch = LOCAL_SWITCH_REMOTE;
    updateSwitchButtons();
    emit setLocalSwitchPosition(LOCAL_SWITCH_REMOTE);
}

void LocalMainPage::onForceTakeControlClicked()
{
    qDebug() << "[LocalMainPage] Force take control clicked";
    emit forceTakeControl();
}

void LocalMainPage::onYieldControlClicked()
{
    qDebug() << "[LocalMainPage] Yield control clicked";
    emit yieldControl();
}

void LocalMainPage::onEcrSwitchEcrClicked()
{
    if (m_ecrSwitch == ECR_SWITCH_ECR) return;
    m_ecrSwitch = ECR_SWITCH_ECR;
    updateSwitchButtons();
    emit setEcrSwitchPosition(ECR_SWITCH_ECR);
}

void LocalMainPage::onEcrSwitchBridgeClicked()
{
    if (m_ecrSwitch == ECR_SWITCH_BRIDGE) return;
    m_ecrSwitch = ECR_SWITCH_BRIDGE;
    updateSwitchButtons();
    emit setEcrSwitchPosition(ECR_SWITCH_BRIDGE);
}

void LocalMainPage::updateSwitchButtons()
{
    auto highlightSwitchBtn = [](QPushButton *btn, bool active) {
        if (active) {
            btn->setStyleSheet(
                "QPushButton { background-color: #4CAF50; color: white;"
                "border: 3px solid #2E7D32; font-size: 11px; font-weight: bold; }"
                "QPushButton:hover { background-color: #66BB6A; }");
        } else {
            btn->setStyleSheet(
                "QPushButton { background-color: #222; color: white;"
                "border: 2px solid #111; font-size: 11px; font-weight: bold; }"
                "QPushButton:hover { background-color: #333; }");
        }
    };

    highlightSwitchBtn(m_btnLocalSwitchLocal, m_localSwitch == LOCAL_SWITCH_LOCAL);
    highlightSwitchBtn(m_btnLocalSwitchRemote, m_localSwitch == LOCAL_SWITCH_REMOTE);
    highlightSwitchBtn(m_btnEcrSwitchEcr, m_ecrSwitch == ECR_SWITCH_ECR);
    highlightSwitchBtn(m_btnEcrSwitchBridge, m_ecrSwitch == ECR_SWITCH_BRIDGE);
}

// ============================================================
// 控制权请求确认
// ============================================================
void LocalMainPage::onTransferRequested(int from, int to)
{
    m_pendingTransferFrom = static_cast<ControlPosition>(from);
    m_pendingTransferTo = static_cast<ControlPosition>(to);
    m_transferCountdown = 5;

    QString fromName;
    switch (static_cast<ControlPosition>(from)) {
    case CONTROL_BRIDGE: fromName = tr("驾驶台"); break;
    case CONTROL_ECR: fromName = tr("集控室"); break;
    case CONTROL_LOCAL: fromName = tr("机旁"); break;
    }

    QString toName;
    switch (static_cast<ControlPosition>(to)) {
    case CONTROL_BRIDGE: toName = tr("驾驶台"); break;
    case CONTROL_ECR: toName = tr("集控室"); break;
    case CONTROL_LOCAL: toName = tr("机旁"); break;
    }

    m_transferRequestLabel->setText(
        tr("控制权切换请求\n\n%1 请求控制权\n切换到 %2 ?\n\n倒计时: %3s")
        .arg(fromName).arg(toName).arg(m_transferCountdown));

    m_transferRequestWidget->setVisible(true);
    m_transferCountdownTimer->start(1000);
}

void LocalMainPage::onConfirmTransferClicked()
{
    m_transferCountdownTimer->stop();
    m_transferRequestWidget->setVisible(false);
    emit confirmControlTransfer(static_cast<int>(m_pendingTransferTo));
}

void LocalMainPage::onRejectTransferClicked()
{
    m_transferCountdownTimer->stop();
    m_transferRequestWidget->setVisible(false);
    emit rejectControlTransfer(static_cast<int>(m_pendingTransferTo));
}

void LocalMainPage::onTransferCountdownTick()
{
    m_transferCountdown--;
    if (m_transferCountdown <= 0) {
        hideTransferRequest();
    } else {
        QString fromName;
        switch (m_pendingTransferFrom) {
        case CONTROL_BRIDGE: fromName = tr("驾驶台"); break;
        case CONTROL_ECR: fromName = tr("集控室"); break;
        case CONTROL_LOCAL: fromName = tr("机旁"); break;
        }

        QString toName;
        switch (m_pendingTransferTo) {
        case CONTROL_BRIDGE: toName = tr("驾驶台"); break;
        case CONTROL_ECR: toName = tr("集控室"); break;
        case CONTROL_LOCAL: toName = tr("机旁"); break;
        }

        m_transferRequestLabel->setText(
            tr("控制权切换请求\n\n%1 请求控制权\n切换到 %2 ?\n\n倒计时: %3s")
            .arg(fromName).arg(toName).arg(m_transferCountdown));
    }
}

void LocalMainPage::hideTransferRequest()
{
    m_transferCountdownTimer->stop();
    m_transferRequestWidget->setVisible(false);
}

// ============================================================
// 外部槽函数
// ============================================================
void LocalMainPage::onSwitchStatesChanged(LocalSwitchPosition local, EcrSwitchPosition ecr)
{
    m_localSwitch = local;
    m_ecrSwitch = ecr;
    updateSwitchButtons();
}

void LocalMainPage::updateDisplays()
{
    onRpmChanged(m_model->currentRpm(), m_model->setpointRpm());
    onFuelIndexChanged(m_model->fuelIndex());
    onAirPressureChanged(m_model->startAirPressure());
    onGearChanged(m_model->currentGear());
    onControlPositionChanged(m_model->currentControl());
    onSystemFlagsChanged();
    onAlarmListChanged();
}

void LocalMainPage::retranslateUi()
{
    m_lblCurrentRpm->setText(QString("%1 rpm").arg(m_model->currentRpm()));
    m_lblSetpointRpm->setText(QString("%1 rpm").arg(m_model->setpointRpm()));
    m_lblFuelIndex->setText(QString("%1 %").arg(m_model->fuelIndex()));
    m_lblAirPressure->setText(QString("%1 bar").arg(m_model->startAirPressure()));
    m_lblGear->setText(gearNameCN(m_model->currentGear()));

    m_lblLocalSwitchTitle->setText(tr("机旁开关:"));
    m_btnLocalSwitchLocal->setText(tr("Local"));
    m_btnLocalSwitchRemote->setText(tr("Remote"));
    m_lblEcrSwitchTitle->setText(tr("集控开关:"));
    m_btnEcrSwitchEcr->setText(tr("ECR"));
    m_btnEcrSwitchBridge->setText(tr("BR"));

    m_btnConfirmTransfer->setText(tr("确认"));
    m_btnRejectTransfer->setText(tr("拒绝"));
}