#include "ecr_main_page.h"
#include "src/core/engine_data.h"
#include <QDebug>
#include <QHBoxLayout>
#include <QVBoxLayout>
#include <QGroupBox>
#include <QMessageBox>
#include "../../../common/can_protocol.h"

EcrMainPage::EcrMainPage(EngineDataModel *model, QWidget *parent)
    : QWidget(parent)
    , m_model(model)
    , m_controller(nullptr)
    , m_localSwitch(LOCAL_SWITCH_REMOTE)
    , m_ecrSwitch(ECR_SWITCH_ECR)
    , m_transferCountdown(5)
    , m_pendingTransferFrom(CONTROL_BRIDGE)
    , m_pendingTransferTo(CONTROL_BRIDGE)
{
    setupUi();
    connectDataModel();
    updateStatusIndicators();
    updateControlButtons();
    updateAuxButtons();
    updateGearButtons();
    updateSwitchButtons();
}

void EcrMainPage::setupUi()
{
    setStyleSheet("background-color: #4b5861;");

    QHBoxLayout *mainLayout = new QHBoxLayout(this);
    mainLayout->setContentsMargins(10, 10, 10, 10);
    mainLayout->setSpacing(10);

    // ===================== 左侧：按钮式车钟 + 状态显示 =====================
    QVBoxLayout *leftLayout = new QVBoxLayout();
    leftLayout->setSpacing(8);

    // --- 按钮式车钟面板 ---
    QGroupBox *pbtGroup = new QGroupBox(tr("PBT - 按钮式车钟"));
    pbtGroup->setStyleSheet(
        "QGroupBox { color: white; font-weight: bold; border: 2px solid #666;"
        "border-radius: 5px; margin-top: 10px; padding-top: 15px; }"
        "QGroupBox::title { subcontrol-origin: margin; left: 10px; }");

    QVBoxLayout *pbtLayout = new QVBoxLayout(pbtGroup);
    pbtLayout->setSpacing(4);

    // 正车按钮（从上到下：海上全速 → 微速）
    QStringList aheadGears = {
        tr("海上全速\n+120 rpm"), tr("全速\n+96 rpm"),
        tr("半速\n+72 rpm"), tr("慢速\n+48 rpm"),
        tr("微速\n+24 rpm")
    };
    for (int i = 0; i < aheadGears.size(); ++i) {
        QPushButton *btn = new QPushButton(aheadGears[i]);
        btn->setMinimumHeight(36);
        btn->setCursor(Qt::PointingHandCursor);
        btn->setAutoDefault(false);
        btn->setStyleSheet(
            "QPushButton { background-color: #2196F3; color: white;"
            "border: 2px solid #1565C0; font-weight: bold; font-size: 10px; }"
            "QPushButton:hover { background-color: #42A5F5; }"
            "QPushButton:pressed { background-color: #1976D2; }");
        int gearIdx = i; // TG_NAV_FULL(0) ~ TG_DEAD_SLOW_AHEAD(4)
        connect(btn, &QPushButton::clicked, this, [this, gearIdx]() {
            onGearButtonClicked(gearIdx);
        });
        pbtLayout->addWidget(btn);
        m_gearButtons.append(btn);
    }

    // 停车按钮
    QPushButton *btnStop = new QPushButton(tr("停车\n0 rpm"));
    btnStop->setMinimumHeight(40);
    btnStop->setCursor(Qt::PointingHandCursor);
    btnStop->setAutoDefault(false);
    btnStop->setStyleSheet(
        "QPushButton { background-color: #FF9800; color: white;"
        "border: 3px solid #E65100; font-weight: bold; font-size: 11px; }"
        "QPushButton:hover { background-color: #FFA726; }"
        "QPushButton:pressed { background-color: #F57C00; }");
    connect(btnStop, &QPushButton::clicked, this, [this]() {
        onGearButtonClicked(5); // TG_STOP
    });
    pbtLayout->addWidget(btnStop);
    m_gearButtons.append(btnStop);

    // 倒车按钮（从上到下：微速 → 应急倒车）
    QStringList asternGears = {
        tr("微速\n-24 rpm"), tr("慢速\n-48 rpm"),
        tr("半速\n-72 rpm"), tr("全速\n-96 rpm"),
        tr("应急倒车\n-120 rpm")
    };
    for (int i = 0; i < asternGears.size(); ++i) {
        QPushButton *btn = new QPushButton(asternGears[i]);
        btn->setMinimumHeight(36);
        btn->setCursor(Qt::PointingHandCursor);
        btn->setAutoDefault(false);
        btn->setStyleSheet(
            "QPushButton { background-color: #f44336; color: white;"
            "border: 2px solid #c62828; font-weight: bold; font-size: 10px; }"
            "QPushButton:hover { background-color: #ef5350; }"
            "QPushButton:pressed { background-color: #d32f2f; }");
        int gearIdx = 6 + i; // TG_DEAD_SLOW_ASTERN(6) ~ TG_EMERG_ASTERN(10)
        connect(btn, &QPushButton::clicked, this, [this, gearIdx]() {
            onGearButtonClicked(gearIdx);
        });
        pbtLayout->addWidget(btn);
        m_gearButtons.append(btn);
    }

    leftLayout->addWidget(pbtGroup);

    // --- 主机参数显示 ---
    QGroupBox *paramGroup = new QGroupBox(tr("主机参数"));
    paramGroup->setStyleSheet(
        "QGroupBox { color: white; font-weight: bold; border: 2px solid #666;"
        "border-radius: 5px; margin-top: 10px; padding-top: 15px; }"
        "QGroupBox::title { subcontrol-origin: margin; left: 10px; }");

    QGridLayout *paramGrid = new QGridLayout(paramGroup);
    paramGrid->setSpacing(6);

    m_lblCurrentRpm = new QLabel(tr("实际转速: 0 rpm"));
    m_lblSetpointRpm = new QLabel(tr("设定转速: 0 rpm"));
    m_lblLeverPos = new QLabel(tr("车钟位置: 停车"));
    m_lblFuelIndex = new QLabel(tr("燃油指数: 0 %"));
    m_lblAirPressure = new QLabel(tr("起动空气: 30 bar"));

    QList<QLabel*> paramLabels = {
        m_lblCurrentRpm, m_lblSetpointRpm, m_lblLeverPos,
        m_lblFuelIndex, m_lblAirPressure
    };
    for (auto *lbl : paramLabels) {
        lbl->setStyleSheet("color: #0f0; font-size: 11px; padding: 2px;");
        lbl->setWordWrap(true);
    }

    paramGrid->addWidget(m_lblCurrentRpm, 0, 0);
    paramGrid->addWidget(m_lblSetpointRpm, 1, 0);
    paramGrid->addWidget(m_lblLeverPos, 2, 0);
    paramGrid->addWidget(m_lblFuelIndex, 3, 0);
    paramGrid->addWidget(m_lblAirPressure, 4, 0);

    leftLayout->addWidget(paramGroup);

    mainLayout->addLayout(leftLayout, 2);

    // ===================== 右侧：控制权 + 辅车钟 + 紧急停车 =====================
    QVBoxLayout *rightLayout = new QVBoxLayout();
    rightLayout->setSpacing(8);

    // --- 状态指示灯 ---
    QGroupBox *statusGroup = new QGroupBox(tr("系统状态"));
    statusGroup->setStyleSheet(
        "QGroupBox { color: white; font-weight: bold; border: 2px solid #666;"
        "border-radius: 5px; margin-top: 10px; padding-top: 15px; }"
        "QGroupBox::title { subcontrol-origin: margin; left: 10px; }");

    QGridLayout *statusGrid = new QGridLayout(statusGroup);
    statusGrid->setSpacing(6);

    m_lblEngReady = new QLabel(tr("主机就绪"));
    m_lblSysReady = new QLabel(tr("系统就绪"));
    m_lblAtSea = new QLabel(tr("航行中"));
    m_lblEcrControl = new QLabel(tr("集控室控制"));
    m_lblWrongWay = new QLabel(tr("错向"));
    m_lblEmergencyStop = new QLabel(tr("紧急停车"));

    QList<QLabel*> statusLabels = {
        m_lblEngReady, m_lblSysReady, m_lblAtSea,
        m_lblEcrControl, m_lblWrongWay, m_lblEmergencyStop
    };
    for (auto *lbl : statusLabels) {
        lbl->setAlignment(Qt::AlignCenter);
        lbl->setMinimumSize(80, 30);
        lbl->setStyleSheet(
            "background-color: #333; color: #555; border: 1px solid #555;"
            "border-radius: 4px; font-size: 9px; font-weight: bold;");
    }

    statusGrid->addWidget(m_lblEngReady, 0, 0);
    statusGrid->addWidget(m_lblSysReady, 0, 1);
    statusGrid->addWidget(m_lblAtSea, 1, 0);
    statusGrid->addWidget(m_lblEcrControl, 1, 1);
    statusGrid->addWidget(m_lblWrongWay, 2, 0);
    statusGrid->addWidget(m_lblEmergencyStop, 2, 1);

    rightLayout->addWidget(statusGroup);

    // --- 控制权按钮 ---
    QGroupBox *ctrlGroup = new QGroupBox(tr("控制权"));
    ctrlGroup->setStyleSheet(
        "QGroupBox { color: white; font-weight: bold; border: 2px solid #666;"
        "border-radius: 5px; margin-top: 10px; padding-top: 15px; }"
        "QGroupBox::title { subcontrol-origin: margin; left: 10px; }");

    QVBoxLayout *ctrlLayout = new QVBoxLayout(ctrlGroup);
    ctrlLayout->setSpacing(6);

    m_btnBridge = new QPushButton(tr("驾驶台 Bridge"));
    m_btnEcr = new QPushButton(tr("集控室 ECR"));
    m_btnLocal = new QPushButton(tr("机旁 Local"));

    QList<QPushButton*> ctrlBtns = {m_btnBridge, m_btnEcr, m_btnLocal};
    for (auto *btn : ctrlBtns) {
        btn->setMinimumHeight(36);
        btn->setCursor(Qt::PointingHandCursor);
        btn->setAutoDefault(false);
        btn->setStyleSheet(
            "QPushButton { background-color: #222; color: white;"
            "border: 2px solid #111; font-weight: bold; font-size: 11px; }"
            "QPushButton:hover { background-color: #333; }");
    }

    connect(m_btnBridge, &QPushButton::clicked, this, &EcrMainPage::onBridgeBtnClicked);
    connect(m_btnEcr, &QPushButton::clicked, this, &EcrMainPage::onEcrBtnClicked);
    connect(m_btnLocal, &QPushButton::clicked, this, &EcrMainPage::onLocalBtnClicked);

    ctrlLayout->addWidget(m_btnBridge);
    ctrlLayout->addWidget(m_btnEcr);
    ctrlLayout->addWidget(m_btnLocal);

    // --- 请求控制权按钮 ---
    QHBoxLayout *reqBtnLayout = new QHBoxLayout();
    reqBtnLayout->setSpacing(6);

    m_btnRequestControl = new QPushButton(tr("请求控制权"));
    m_btnRequestControl->setMinimumHeight(38);
    m_btnRequestControl->setCursor(Qt::PointingHandCursor);
    m_btnRequestControl->setAutoDefault(false);
    m_btnRequestControl->setStyleSheet(
        "QPushButton { background-color: #FF9800; color: white;"
        "border: 2px solid #E65100; font-weight: bold; font-size: 12px; border-radius: 4px; }"
        "QPushButton:hover { background-color: #FFA726; }"
        "QPushButton:pressed { background-color: #F57C00; }");
    connect(m_btnRequestControl, &QPushButton::clicked, this, &EcrMainPage::onRequestControlClicked);

    reqBtnLayout->addWidget(m_btnRequestControl);
    ctrlLayout->addLayout(reqBtnLayout);

    rightLayout->addWidget(ctrlGroup);

    // --- 辅车钟 ---
    QGroupBox *auxGroup = new QGroupBox(tr("辅车钟"));
    auxGroup->setStyleSheet(
        "QGroupBox { color: white; font-weight: bold; border: 2px solid #666;"
        "border-radius: 5px; margin-top: 10px; padding-top: 15px; }"
        "QGroupBox::title { subcontrol-origin: margin; left: 10px; }");

    QHBoxLayout *auxLayout = new QHBoxLayout(auxGroup);
    auxLayout->setSpacing(6);

    m_btnAuxAtSea = new QPushButton(tr("定速航行"));
    m_btnAuxStandBy = new QPushButton(tr("备车"));
    m_btnAuxFwe = new QPushButton(tr("完车"));

    QList<QPushButton*> auxBtns = {m_btnAuxAtSea, m_btnAuxStandBy, m_btnAuxFwe};
    for (auto *btn : auxBtns) {
        btn->setMinimumHeight(36);
        btn->setCursor(Qt::PointingHandCursor);
        btn->setAutoDefault(false);
        btn->setStyleSheet(
            "QPushButton { background-color: #222; color: white;"
            "border: 2px solid #111; font-weight: bold; font-size: 10px; }"
            "QPushButton:hover { background-color: #333; }");
    }

    connect(m_btnAuxAtSea, &QPushButton::clicked, this, &EcrMainPage::onAuxAtSeaClicked);
    connect(m_btnAuxStandBy, &QPushButton::clicked, this, &EcrMainPage::onAuxStandByClicked);
    connect(m_btnAuxFwe, &QPushButton::clicked, this, &EcrMainPage::onAuxFweClicked);

    auxLayout->addWidget(m_btnAuxAtSea);
    auxLayout->addWidget(m_btnAuxStandBy);
    auxLayout->addWidget(m_btnAuxFwe);

    rightLayout->addWidget(auxGroup);

    // --- 转换开关 ---
    QGroupBox *switchGroup = new QGroupBox(tr("转换开关"));
    switchGroup->setStyleSheet(
        "QGroupBox { color: white; font-weight: bold; border: 2px solid #666;"
        "border-radius: 5px; margin-top: 10px; padding-top: 15px; }"
        "QGroupBox::title { subcontrol-origin: margin; left: 10px; }");

    QVBoxLayout *switchLayout = new QVBoxLayout(switchGroup);
    switchLayout->setSpacing(6);

    // 机旁转换开关
    QHBoxLayout *localSwitchLayout = new QHBoxLayout();
    m_lblLocalSwitchTitle = new QLabel(tr("机旁开关:"));
    m_lblLocalSwitchTitle->setStyleSheet("color: #aaa; font-size: 10px;");
    m_btnLocalSwitchLocal = new QPushButton(tr("Local"));
    m_btnLocalSwitchRemote = new QPushButton(tr("Remote"));

    QList<QPushButton*> localBtns = {m_btnLocalSwitchLocal, m_btnLocalSwitchRemote};
    for (auto *btn : localBtns) {
        btn->setMinimumSize(50, 28);
        btn->setCursor(Qt::PointingHandCursor);
        btn->setAutoDefault(false);
        btn->setStyleSheet(
            "QPushButton { background-color: #222; color: white;"
            "border: 2px solid #111; font-size: 9px; font-weight: bold; }"
            "QPushButton:hover { background-color: #333; }");
    }

    connect(m_btnLocalSwitchLocal, &QPushButton::clicked, this, &EcrMainPage::onLocalSwitchLocalClicked);
    connect(m_btnLocalSwitchRemote, &QPushButton::clicked, this, &EcrMainPage::onLocalSwitchRemoteClicked);

    localSwitchLayout->addWidget(m_lblLocalSwitchTitle);
    localSwitchLayout->addWidget(m_btnLocalSwitchLocal);
    localSwitchLayout->addWidget(m_btnLocalSwitchRemote);
    switchLayout->addLayout(localSwitchLayout);

    // 集控室转换开关
    QHBoxLayout *ecrSwitchLayout = new QHBoxLayout();
    m_lblEcrSwitchTitle = new QLabel(tr("集控开关:"));
    m_lblEcrSwitchTitle->setStyleSheet("color: #aaa; font-size: 10px;");
    m_btnEcrSwitchEcr = new QPushButton(tr("ECR"));
    m_btnEcrSwitchBridge = new QPushButton(tr("BR"));

    QList<QPushButton*> ecrBtns = {m_btnEcrSwitchEcr, m_btnEcrSwitchBridge};
    for (auto *btn : ecrBtns) {
        btn->setMinimumSize(50, 28);
        btn->setCursor(Qt::PointingHandCursor);
        btn->setAutoDefault(false);
        btn->setStyleSheet(
            "QPushButton { background-color: #222; color: white;"
            "border: 2px solid #111; font-size: 9px; font-weight: bold; }"
            "QPushButton:hover { background-color: #333; }");
    }

    connect(m_btnEcrSwitchEcr, &QPushButton::clicked, this, &EcrMainPage::onEcrSwitchEcrClicked);
    connect(m_btnEcrSwitchBridge, &QPushButton::clicked, this, &EcrMainPage::onEcrSwitchBridgeClicked);

    ecrSwitchLayout->addWidget(m_lblEcrSwitchTitle);
    ecrSwitchLayout->addWidget(m_btnEcrSwitchEcr);
    ecrSwitchLayout->addWidget(m_btnEcrSwitchBridge);
    switchLayout->addLayout(ecrSwitchLayout);

    rightLayout->addWidget(switchGroup);

    // --- 控制权请求确认区域 ---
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
    rightLayout->addWidget(m_transferRequestWidget);

    // 倒计时定时器和闪灯定时器
    m_transferCountdownTimer = new QTimer(this);
    m_transferFlashTimer = new QTimer(this);
    connect(m_btnConfirmTransfer, &QPushButton::clicked, this, &EcrMainPage::onConfirmTransferClicked);
    connect(m_btnRejectTransfer, &QPushButton::clicked, this, &EcrMainPage::onRejectTransferClicked);
    connect(m_transferCountdownTimer, &QTimer::timeout, this, &EcrMainPage::onTransferCountdownTick);
    connect(m_transferFlashTimer, &QTimer::timeout, this, &EcrMainPage::onTransferFlashTick);

    // --- 紧急停车按钮 ---
    m_btnEmergencyStop = new QPushButton(tr("紧急停车\nEMERGENCY STOP"));
    m_btnEmergencyStop->setFixedSize(120, 80);
    m_btnEmergencyStop->setCursor(Qt::PointingHandCursor);
    m_btnEmergencyStop->setAutoDefault(false);
    m_btnEmergencyStop->setStyleSheet(
        "QPushButton { background-color: #a00; color: white;"
        "border: 4px solid #fff; border-radius: 5px;"
        "font-weight: bold; font-size: 12px; }"
        "QPushButton:hover { background-color: #c22; }"
        "QPushButton:pressed { background-color: #800; }");
    connect(m_btnEmergencyStop, &QPushButton::clicked, this, &EcrMainPage::onEmergencyStopClicked);
    rightLayout->addWidget(m_btnEmergencyStop, 0, Qt::AlignCenter);

    rightLayout->addStretch();

    mainLayout->addLayout(rightLayout, 1);
}

void EcrMainPage::connectDataModel()
{
    connect(m_model, &EngineDataModel::rpmChanged, this, &EcrMainPage::onRpmChanged);
    connect(m_model, &EngineDataModel::leverPositionChanged, this, &EcrMainPage::onLeverPositionChanged);
    connect(m_model, &EngineDataModel::fuelIndexChanged, this, &EcrMainPage::onFuelIndexChanged);
    connect(m_model, &EngineDataModel::airPressureChanged, this, &EcrMainPage::onAirPressureChanged);
    connect(m_model, &EngineDataModel::controlPositionChanged, this, &EcrMainPage::onControlPositionChanged);
    connect(m_model, &EngineDataModel::auxStateChanged, this, &EcrMainPage::onAuxStateChanged);
    connect(m_model, &EngineDataModel::gearChanged, this, &EcrMainPage::onGearChanged);
    connect(m_model, &EngineDataModel::systemFlagsChanged, this, &EcrMainPage::onSystemFlagsChanged);
}

// ============================================================
// 数据更新槽
// ============================================================
void EcrMainPage::onRpmChanged(int current, int setpoint)
{
    m_lblCurrentRpm->setText(tr("实际转速: %1 rpm").arg(current));
    m_lblSetpointRpm->setText(tr("设定转速: %1 rpm").arg(setpoint));
}

void EcrMainPage::onLeverPositionChanged(int pos)
{
    m_lblLeverPos->setText(tr("车钟位置: %1 rpm").arg(pos));
}

void EcrMainPage::onFuelIndexChanged(int idx)
{
    m_lblFuelIndex->setText(tr("燃油指数: %1 %").arg(idx));
}

void EcrMainPage::onAirPressureChanged(int bar)
{
    m_lblAirPressure->setText(tr("起动空气: %1 bar").arg(bar));
}

void EcrMainPage::onControlPositionChanged(ControlPosition pos)
{
    Q_UNUSED(pos)
    updateControlButtons();
    updateStatusIndicators();
}

void EcrMainPage::onAuxStateChanged(AuxTelegraphState state)
{
    Q_UNUSED(state)
    updateAuxButtons();
    updateStatusIndicators();
}

void EcrMainPage::onGearChanged(TelegraphGear gear)
{
    Q_UNUSED(gear)
    updateGearButtons();
}

void EcrMainPage::onSystemFlagsChanged()
{
    updateStatusIndicators();
}

// ============================================================
// 按钮操作
// ============================================================
void EcrMainPage::onGearButtonClicked(int gearIndex)
{
    TelegraphGear gear = static_cast<TelegraphGear>(gearIndex);
    qDebug() << "[EcrMainPage] Gear button clicked:" << gearNameCN(gear);
    emit telegraphGearSelected(gear);
}

void EcrMainPage::onBridgeBtnClicked()
{
    if (m_model->currentControl() == CONTROL_BRIDGE) return;
    emit controlChangeRequested(CONTROL_BRIDGE);
}

void EcrMainPage::onEcrBtnClicked()
{
    if (m_model->currentControl() == CONTROL_ECR) return;
    emit controlChangeRequested(CONTROL_ECR);
}

void EcrMainPage::onRequestControlClicked()
{
    qDebug() << "[EcrMainPage] Request control from Bridge button clicked";
    emit requestControlFromBridge();
}

void EcrMainPage::onLocalBtnClicked()
{
    if (m_model->currentControl() == CONTROL_LOCAL) return;
    emit controlChangeRequested(CONTROL_LOCAL);
}

void EcrMainPage::onEmergencyStopClicked()
{
    auto flags = m_model->systemFlags();
    if (flags.emergencyStop) {
        QMessageBox::StandardButton reply = QMessageBox::question(
            this, tr("紧急停车复位"),
            tr("复位紧急停车？\n（确认手柄在停车位置）"),
            QMessageBox::Yes | QMessageBox::No, QMessageBox::No);
        if (reply == QMessageBox::Yes) {
            emit emergencyStopRequested();
        }
    } else {
        QMessageBox::StandardButton reply = QMessageBox::critical(
            this, tr("紧急停车"),
            tr("激活紧急停车？\n这将立即切断燃油供应！"),
            QMessageBox::Yes | QMessageBox::No, QMessageBox::No);
        if (reply == QMessageBox::Yes) {
            emit emergencyStopRequested();
        }
    }
}

void EcrMainPage::onAuxAtSeaClicked()
{
    emit auxTelegraphChanged(AUX_NAV);
}

void EcrMainPage::onAuxStandByClicked()
{
    emit auxTelegraphChanged(AUX_SBE);
}

void EcrMainPage::onAuxFweClicked()
{
    emit auxTelegraphChanged(AUX_FWE);
}

// ============================================================
// 辅助更新
// ============================================================
void EcrMainPage::updateControlButtons()
{
    ControlPosition current = m_model->currentControl();

    auto highlightBtn = [](QPushButton *btn, bool active) {
        if (active) {
            btn->setStyleSheet(
                "QPushButton { background-color: #4CAF50; color: white;"
                "border: 3px solid #2E7D32; font-weight: bold; font-size: 11px; }"
                "QPushButton:hover { background-color: #66BB6A; }");
        } else {
            btn->setStyleSheet(
                "QPushButton { background-color: #222; color: white;"
                "border: 2px solid #111; font-weight: bold; font-size: 11px; }"
                "QPushButton:hover { background-color: #333; }");
        }
    };

    highlightBtn(m_btnBridge, current == CONTROL_BRIDGE);
    highlightBtn(m_btnEcr, current == CONTROL_ECR);
    highlightBtn(m_btnLocal, current == CONTROL_LOCAL);
}

void EcrMainPage::updateAuxButtons()
{
    AuxTelegraphState current = m_model->auxState();

    auto highlightAux = [](QPushButton *btn, bool active) {
        if (active) {
            btn->setStyleSheet(
                "QPushButton { background-color: #4CAF50; color: white;"
                "border: 3px solid #2E7D32; font-weight: bold; font-size: 10px; }"
                "QPushButton:hover { background-color: #66BB6A; }");
        } else {
            btn->setStyleSheet(
                "QPushButton { background-color: #222; color: white;"
                "border: 2px solid #111; font-weight: bold; font-size: 10px; }"
                "QPushButton:hover { background-color: #333; }");
        }
    };

    highlightAux(m_btnAuxAtSea, current == AUX_NAV);
    highlightAux(m_btnAuxStandBy, current == AUX_SBE);
    highlightAux(m_btnAuxFwe, current == AUX_FWE);
}

void EcrMainPage::updateGearButtons()
{
    TelegraphGear currentGear = m_model->currentGear();

    // 恢复所有按钮为默认样式
    for (int i = 0; i < m_gearButtons.size(); ++i) {
        QString style;
        if (i < 5) {
            // 正车按钮
            style = "QPushButton { background-color: #2196F3; color: white;"
                    "border: 2px solid #1565C0; font-weight: bold; font-size: 10px; }"
                    "QPushButton:hover { background-color: #42A5F5; }"
                    "QPushButton:pressed { background-color: #1976D2; }";
        } else if (i == 5) {
            // 停车按钮
            style = "QPushButton { background-color: #FF9800; color: white;"
                    "border: 3px solid #E65100; font-weight: bold; font-size: 11px; }"
                    "QPushButton:hover { background-color: #FFA726; }"
                    "QPushButton:pressed { background-color: #F57C00; }";
        } else {
            // 倒车按钮
            style = "QPushButton { background-color: #f44336; color: white;"
                    "border: 2px solid #c62828; font-weight: bold; font-size: 10px; }"
                    "QPushButton:hover { background-color: #ef5350; }"
                    "QPushButton:pressed { background-color: #d32f2f; }";
        }

        // 高亮当前挡位
        if (i == static_cast<int>(currentGear)) {
            style.replace("background-color:", "background-color: #FFD700; color: black; /*");
            // 使用更醒目的高亮
            if (i < 5) {
                style = "QPushButton { background-color: #64B5F6; color: black;"
                        "border: 3px solid #0D47A1; font-weight: bold; font-size: 10px; }";
            } else if (i == 5) {
                style = "QPushButton { background-color: #FFB74D; color: black;"
                        "border: 4px solid #BF360C; font-weight: bold; font-size: 11px; }";
            } else {
                style = "QPushButton { background-color: #EF9A9A; color: black;"
                        "border: 3px solid #B71C1C; font-weight: bold; font-size: 10px; }";
            }
        }

        m_gearButtons[i]->setStyleSheet(style);
    }
}

void EcrMainPage::updateStatusIndicators()
{
    auto flags = m_model->systemFlags();
    ControlPosition ctrl = m_model->currentControl();

    // 主机就绪
    m_lblEngReady->setStyleSheet(
        QString("background-color: %1; color: %2; border: 1px solid #555;"
                "border-radius: 4px; font-size: 9px; font-weight: bold;")
        .arg(flags.engineReady ? "#4CAF50" : "#333")
        .arg(flags.engineReady ? "white" : "#555"));

    // 系统就绪
    m_lblSysReady->setStyleSheet(
        QString("background-color: %1; color: %2; border: 1px solid #555;"
                "border-radius: 4px; font-size: 9px; font-weight: bold;")
        .arg(flags.systemReady ? "#4CAF50" : "#333")
        .arg(flags.systemReady ? "white" : "#555"));

    // 航行中
    m_lblAtSea->setStyleSheet(
        QString("background-color: %1; color: %2; border: 1px solid #555;"
                "border-radius: 4px; font-size: 9px; font-weight: bold;")
        .arg(flags.atSea ? "#4CAF50" : "#333")
        .arg(flags.atSea ? "white" : "#555"));

    // 集控室控制
    bool isEcr = (ctrl == CONTROL_ECR);
    m_lblEcrControl->setStyleSheet(
        QString("background-color: %1; color: %2; border: 1px solid #555;"
                "border-radius: 4px; font-size: 9px; font-weight: bold;")
        .arg(isEcr ? "#FF9800" : "#333")
        .arg(isEcr ? "white" : "#555"));

    // 错向报警
    m_lblWrongWay->setStyleSheet(
        QString("background-color: %1; color: %2; border: 1px solid #555;"
                "border-radius: 4px; font-size: 9px; font-weight: bold;")
        .arg(flags.wrongWay ? "#ff0000" : "#333")
        .arg(flags.wrongWay ? "white" : "#555"));

    // 紧急停车
    m_lblEmergencyStop->setStyleSheet(
        QString("background-color: %1; color: %2; border: 1px solid #555;"
                "border-radius: 4px; font-size: 9px; font-weight: bold;")
        .arg(flags.emergencyStop ? "#ff0000" : "#333")
        .arg(flags.emergencyStop ? "white" : "#555"));
}

// ============================================================
// 转换开关操作
// ============================================================
void EcrMainPage::onLocalSwitchLocalClicked()
{
    if (m_localSwitch == LOCAL_SWITCH_LOCAL) return;
    m_localSwitch = LOCAL_SWITCH_LOCAL;
    updateSwitchButtons();
    emit setLocalSwitchPosition(LOCAL_SWITCH_LOCAL);
}

void EcrMainPage::onLocalSwitchRemoteClicked()
{
    if (m_localSwitch == LOCAL_SWITCH_REMOTE) return;
    m_localSwitch = LOCAL_SWITCH_REMOTE;
    updateSwitchButtons();
    emit setLocalSwitchPosition(LOCAL_SWITCH_REMOTE);
}

void EcrMainPage::onEcrSwitchEcrClicked()
{
    if (m_ecrSwitch == ECR_SWITCH_ECR) return;
    m_ecrSwitch = ECR_SWITCH_ECR;
    updateSwitchButtons();
    emit setEcrSwitchPosition(ECR_SWITCH_ECR);
}

void EcrMainPage::onEcrSwitchBridgeClicked()
{
    if (m_ecrSwitch == ECR_SWITCH_BRIDGE) return;
    m_ecrSwitch = ECR_SWITCH_BRIDGE;
    updateSwitchButtons();
    emit setEcrSwitchPosition(ECR_SWITCH_BRIDGE);
}

void EcrMainPage::updateSwitchButtons()
{
    auto highlightSwitchBtn = [](QPushButton *btn, bool active) {
        if (active) {
            btn->setStyleSheet(
                "QPushButton { background-color: #4CAF50; color: white;"
                "border: 3px solid #2E7D32; font-size: 9px; font-weight: bold; }"
                "QPushButton:hover { background-color: #66BB6A; }");
        } else {
            btn->setStyleSheet(
                "QPushButton { background-color: #222; color: white;"
                "border: 2px solid #111; font-size: 9px; font-weight: bold; }"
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
void EcrMainPage::onTransferRequested(int from, int to)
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
    m_transferFlashTimer->start(300);
}

void EcrMainPage::onConfirmTransferClicked()
{
    m_transferCountdownTimer->stop();
    m_transferFlashTimer->stop();
    resetTransferButtonsStyle();
    m_transferRequestWidget->setVisible(false);
    emit confirmControlTransfer(static_cast<int>(m_pendingTransferTo));
}

void EcrMainPage::onRejectTransferClicked()
{
    m_transferCountdownTimer->stop();
    m_transferFlashTimer->stop();
    resetTransferButtonsStyle();
    m_transferRequestWidget->setVisible(false);
    emit rejectControlTransfer(static_cast<int>(m_pendingTransferTo));
}

void EcrMainPage::onTransferCountdownTick()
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

void EcrMainPage::hideTransferRequest()
{
    m_transferCountdownTimer->stop();
    m_transferFlashTimer->stop();
    resetTransferButtonsStyle();
    m_transferRequestWidget->setVisible(false);
}

void EcrMainPage::onTransferFlashTick()
{
    static bool toggle = false;
    toggle = !toggle;

    if (toggle) {
        m_btnConfirmTransfer->setStyleSheet(
            "QPushButton { background-color: #FFEB3B; color: black; border: none; "
            "border-radius: 6px; padding: 8px 16px; font-weight: bold; font-size: 12px; "
            "box-shadow: 0 0 15px #FFEB3B; }");
        m_btnRejectTransfer->setStyleSheet(
            "QPushButton { background-color: #FF9800; color: white; border: none; "
            "border-radius: 6px; padding: 8px 16px; font-weight: bold; font-size: 12px; "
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

void EcrMainPage::resetTransferButtonsStyle()
{
    m_btnConfirmTransfer->setStyleSheet(
        "QPushButton { background-color: #4CAF50; color: white; border: none; "
        "border-radius: 6px; padding: 8px 16px; font-weight: bold; font-size: 12px; }"
        "QPushButton:hover { background-color: #66BB6A; }"
        "QPushButton:pressed { background-color: #388E3C; }");

    m_btnRejectTransfer->setStyleSheet(
        "QPushButton { background-color: #f44336; color: white; border: none; "
        "border-radius: 6px; padding: 8px 16px; font-weight: bold; font-size: 12px; }"
        "QPushButton:hover { background-color: #ef5350; }"
        "QPushButton:pressed { background-color: #D32F2F; }");
}

// ============================================================
// 外部槽函数
// ============================================================
void EcrMainPage::onSwitchStatesChanged(LocalSwitchPosition local, EcrSwitchPosition ecr)
{
    m_localSwitch = local;
    m_ecrSwitch = ecr;
    updateSwitchButtons();
}

// ============================================================
// UI 更新
// ============================================================
void EcrMainPage::retranslateUi()
{
    QStringList aheadGears = {
        tr("海上全速\n+120 rpm"), tr("全速\n+96 rpm"),
        tr("半速\n+72 rpm"), tr("慢速\n+48 rpm"),
        tr("微速\n+24 rpm")
    };
    for (int i = 0; i < aheadGears.size(); ++i) {
        if (i < m_gearButtons.size()) m_gearButtons[i]->setText(aheadGears[i]);
    }
    if (m_gearButtons.size() > 5) m_gearButtons[5]->setText(tr("停车\n0 rpm"));
    QStringList asternGears = {
        tr("微速\n-24 rpm"), tr("慢速\n-48 rpm"),
        tr("半速\n-72 rpm"), tr("全速\n-96 rpm"),
        tr("应急倒车\n-120 rpm")
    };
    for (int i = 0; i < asternGears.size(); ++i) {
        int idx = 6 + i;
        if (idx < m_gearButtons.size()) m_gearButtons[idx]->setText(asternGears[i]);
    }

    m_lblCurrentRpm->setText(tr("实际转速: %1 rpm").arg(m_model->currentRpm()));
    m_lblSetpointRpm->setText(tr("设定转速: %1 rpm").arg(m_model->setpointRpm()));
    m_lblFuelIndex->setText(tr("燃油指数: %1 %").arg(m_model->fuelIndex()));
    m_lblAirPressure->setText(tr("起动空气: %1 bar").arg(m_model->startAirPressure()));

    m_lblEngReady->setText(tr("主机就绪"));
    m_lblSysReady->setText(tr("系统就绪"));
    m_lblAtSea->setText(tr("航行中"));
    m_lblEcrControl->setText(tr("集控室控制"));
    m_lblWrongWay->setText(tr("错向"));
    m_lblEmergencyStop->setText(tr("紧急停车"));

    m_btnBridge->setText(tr("驾驶台 Bridge"));
    m_btnEcr->setText(tr("集控室 ECR"));
    m_btnLocal->setText(tr("机旁 Local"));

    m_btnAuxAtSea->setText(tr("定速航行"));
    m_btnAuxStandBy->setText(tr("备车"));
    m_btnAuxFwe->setText(tr("完车"));

    m_btnEmergencyStop->setText(tr("紧急停车\nEMERGENCY STOP"));

    // 转换开关
    m_lblLocalSwitchTitle->setText(tr("机旁开关:"));
    m_btnLocalSwitchLocal->setText(tr("Local"));
    m_btnLocalSwitchRemote->setText(tr("Remote"));
    m_lblEcrSwitchTitle->setText(tr("集控开关:"));
    m_btnEcrSwitchEcr->setText(tr("ECR"));
    m_btnEcrSwitchBridge->setText(tr("BR"));

    // 控制权确认按钮
    m_btnConfirmTransfer->setText(tr("确认"));
    m_btnRejectTransfer->setText(tr("拒绝"));
}
