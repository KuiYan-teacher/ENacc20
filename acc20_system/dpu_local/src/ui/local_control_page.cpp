#include "local_control_page.h"
#include "src/core/engine_data.h"

#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QGridLayout>
#include <QGroupBox>
#include <QMessageBox>

LocalControlPage::LocalControlPage(EngineDataModel *model, QWidget *parent)
    : QWidget(parent)
    , m_model(model)
{
    setupUi();

    connect(m_model, &EngineDataModel::controlPositionChanged,
            this, &LocalControlPage::onControlPositionChanged);
    connect(m_model, &EngineDataModel::systemFlagsChanged,
            this, &LocalControlPage::onSystemFlagsChanged);

    updateControlState();
}

void LocalControlPage::setupUi()
{
    setStyleSheet("background-color: #4b5861;");

    QVBoxLayout *mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(10, 10, 10, 10);
    mainLayout->setSpacing(10);

    // 标题
    QLabel *title = new QLabel(tr("机旁操纵 — Local Manoeuvring"));
    title->setStyleSheet("color: white; font-weight: bold; font-size: 14px; border: none;");
    title->setAlignment(Qt::AlignCenter);
    mainLayout->addWidget(title);

    // ===================== 控制权管理 =====================
    QGroupBox *ctrlGroup = new QGroupBox(tr("控制权管理"));
    ctrlGroup->setStyleSheet(
        "QGroupBox { color: white; font-weight: bold; border: 2px solid #666;"
        "border-radius: 5px; margin-top: 10px; padding-top: 15px; }"
        "QGroupBox::title { subcontrol-origin: margin; left: 10px; }");

    QVBoxLayout *ctrlLayout = new QVBoxLayout(ctrlGroup);
    ctrlLayout->setSpacing(8);

    m_lblControlStatus = new QLabel(tr("当前: 机旁控制"));
    m_lblControlStatus->setAlignment(Qt::AlignCenter);
    m_lblControlStatus->setStyleSheet(
        "background-color: #9E9E9E; color: white; border: 1px solid #555;"
        "padding: 6px; font-weight: bold; font-size: 12px; border-radius: 4px;");
    ctrlLayout->addWidget(m_lblControlStatus);

    QHBoxLayout *ctrlBtnLayout = new QHBoxLayout();
    ctrlBtnLayout->setSpacing(8);

    m_btnForceTakeControl = new QPushButton(tr("强制取得控制权"));
    m_btnForceTakeControl->setMinimumHeight(44);
    m_btnForceTakeControl->setCursor(Qt::PointingHandCursor);
    m_btnForceTakeControl->setAutoDefault(false);
    m_btnForceTakeControl->setStyleSheet(
        "QPushButton { background-color: #f44336; color: white;"
        "border: 3px solid #c62828; font-weight: bold; font-size: 12px; }"
        "QPushButton:hover { background-color: #ef5350; }"
        "QPushButton:pressed { background-color: #d32f2f; }");
    connect(m_btnForceTakeControl, &QPushButton::clicked,
            this, &LocalControlPage::onForceTakeControlClicked);

    m_btnYieldToEcr = new QPushButton(tr("交出给集控室"));
    m_btnYieldToEcr->setMinimumHeight(44);
    m_btnYieldToEcr->setCursor(Qt::PointingHandCursor);
    m_btnYieldToEcr->setAutoDefault(false);
    m_btnYieldToEcr->setStyleSheet(
        "QPushButton { background-color: #FF9800; color: white;"
        "border: 2px solid #E65100; font-weight: bold; font-size: 12px; }"
        "QPushButton:hover { background-color: #FFA726; }");
    connect(m_btnYieldToEcr, &QPushButton::clicked,
            this, &LocalControlPage::onYieldToEcrClicked);

    m_btnYieldToBridge = new QPushButton(tr("交出给驾驶台"));
    m_btnYieldToBridge->setMinimumHeight(44);
    m_btnYieldToBridge->setCursor(Qt::PointingHandCursor);
    m_btnYieldToBridge->setAutoDefault(false);
    m_btnYieldToBridge->setStyleSheet(
        "QPushButton { background-color: #2196F3; color: white;"
        "border: 2px solid #1565C0; font-weight: bold; font-size: 12px; }"
        "QPushButton:hover { background-color: #42A5F5; }");
    connect(m_btnYieldToBridge, &QPushButton::clicked,
            this, &LocalControlPage::onYieldToBridgeClicked);

    ctrlBtnLayout->addWidget(m_btnForceTakeControl);
    ctrlBtnLayout->addWidget(m_btnYieldToEcr);
    ctrlBtnLayout->addWidget(m_btnYieldToBridge);
    ctrlLayout->addLayout(ctrlBtnLayout);

    mainLayout->addWidget(ctrlGroup);

    // ===================== 主机直接控制 =====================
    QGroupBox *engineGroup = new QGroupBox(tr("主机直接控制"));
    engineGroup->setStyleSheet(
        "QGroupBox { color: white; font-weight: bold; border: 2px solid #666;"
        "border-radius: 5px; margin-top: 10px; padding-top: 15px; }"
        "QGroupBox::title { subcontrol-origin: margin; left: 10px; }");

    QGridLayout *engineGrid = new QGridLayout(engineGroup);
    engineGrid->setSpacing(10);

    // 起动按钮
    m_btnStart = new QPushButton(tr("起动\nSTART"));
    m_btnStart->setFixedSize(100, 80);
    m_btnStart->setCursor(Qt::PointingHandCursor);
    m_btnStart->setAutoDefault(false);
    m_btnStart->setStyleSheet(
        "QPushButton { background-color: #4CAF50; color: white;"
        "border: 3px solid #2E7D32; border-radius: 8px;"
        "font-weight: bold; font-size: 14px; }"
        "QPushButton:hover { background-color: #66BB6A; }"
        "QPushButton:pressed { background-color: #388E3C; }");
    connect(m_btnStart, &QPushButton::clicked,
            this, &LocalControlPage::onStartClicked);
    engineGrid->addWidget(m_btnStart, 0, 0);

    // 停车按钮
    m_btnStop = new QPushButton(tr("停车\nSTOP"));
    m_btnStop->setFixedSize(100, 80);
    m_btnStop->setCursor(Qt::PointingHandCursor);
    m_btnStop->setAutoDefault(false);
    m_btnStop->setStyleSheet(
        "QPushButton { background-color: #FF9800; color: white;"
        "border: 3px solid #E65100; border-radius: 8px;"
        "font-weight: bold; font-size: 14px; }"
        "QPushButton:hover { background-color: #FFA726; }"
        "QPushButton:pressed { background-color: #F57C00; }");
    connect(m_btnStop, &QPushButton::clicked,
            this, &LocalControlPage::onStopClicked);
    engineGrid->addWidget(m_btnStop, 0, 1);

    // 正车按钮
    m_btnAhead = new QPushButton(tr("正车\nAHEAD"));
    m_btnAhead->setFixedSize(100, 80);
    m_btnAhead->setCursor(Qt::PointingHandCursor);
    m_btnAhead->setAutoDefault(false);
    m_btnAhead->setStyleSheet(
        "QPushButton { background-color: #2196F3; color: white;"
        "border: 3px solid #1565C0; border-radius: 8px;"
        "font-weight: bold; font-size: 14px; }"
        "QPushButton:hover { background-color: #42A5F5; }"
        "QPushButton:pressed { background-color: #1976D2; }");
    connect(m_btnAhead, &QPushButton::clicked,
            this, &LocalControlPage::onAheadClicked);
    engineGrid->addWidget(m_btnAhead, 0, 2);

    // 倒车按钮
    m_btnAstern = new QPushButton(tr("倒车\nASTERN"));
    m_btnAstern->setFixedSize(100, 80);
    m_btnAstern->setCursor(Qt::PointingHandCursor);
    m_btnAstern->setAutoDefault(false);
    m_btnAstern->setStyleSheet(
        "QPushButton { background-color: #f44336; color: white;"
        "border: 3px solid #c62828; border-radius: 8px;"
        "font-weight: bold; font-size: 14px; }"
        "QPushButton:hover { background-color: #ef5350; }"
        "QPushButton:pressed { background-color: #d32f2f; }");
    connect(m_btnAstern, &QPushButton::clicked,
            this, &LocalControlPage::onAsternClicked);
    engineGrid->addWidget(m_btnAstern, 0, 3);

    mainLayout->addWidget(engineGroup);

    // ===================== 紧急停车 =====================
    QHBoxLayout *emgLayout = new QHBoxLayout();
    emgLayout->addStretch();

    m_btnEmergencyStop = new QPushButton(tr("紧急停车\nEMERGENCY STOP"));
    m_btnEmergencyStop->setFixedSize(160, 100);
    m_btnEmergencyStop->setCursor(Qt::PointingHandCursor);
    m_btnEmergencyStop->setAutoDefault(false);
    m_btnEmergencyStop->setStyleSheet(
        "QPushButton { background-color: #a00; color: white;"
        "border: 5px solid #fff; border-radius: 8px;"
        "font-weight: bold; font-size: 16px; }"
        "QPushButton:hover { background-color: #c22; }"
        "QPushButton:pressed { background-color: #800; }");
    connect(m_btnEmergencyStop, &QPushButton::clicked,
            this, &LocalControlPage::onEmergencyStopClicked);
    emgLayout->addWidget(m_btnEmergencyStop);

    emgLayout->addStretch();
    mainLayout->addLayout(emgLayout);

    // ===================== 主机状态 =====================
    m_lblEngineStatus = new QLabel(tr("主机状态: 待机"));
    m_lblEngineStatus->setAlignment(Qt::AlignCenter);
    m_lblEngineStatus->setStyleSheet(
        "background-color: #333; color: #aaa; border: 1px solid #555;"
        "padding: 6px; font-size: 11px; border-radius: 4px;");
    mainLayout->addWidget(m_lblEngineStatus);

    mainLayout->addStretch();

    // ===================== 返回按钮 =====================
    QHBoxLayout *returnLayout = new QHBoxLayout();
    returnLayout->addStretch();

    m_btnReturn = new QPushButton(tr("返回"));
    m_btnReturn->setMinimumSize(100, 36);
    m_btnReturn->setCursor(Qt::PointingHandCursor);
    m_btnReturn->setAutoDefault(false);
    m_btnReturn->setStyleSheet(
        "QPushButton { background-color: #666; color: white;"
        "border: 2px solid #444; font-weight: bold; font-size: 11px; }"
        "QPushButton:hover { background-color: #888; }");
    connect(m_btnReturn, &QPushButton::clicked,
            this, &LocalControlPage::onReturnClicked);

    returnLayout->addWidget(m_btnReturn);
    returnLayout->addStretch();
    mainLayout->addLayout(returnLayout);
}

// ============================================================
// 按钮操作
// ============================================================
void LocalControlPage::onForceTakeControlClicked()
{
    QMessageBox::StandardButton reply = QMessageBox::warning(
        this, tr("强制取得控制权"),
        tr("确认强制取得控制权？\n这将立即从当前控制位置夺取控制权！"),
        QMessageBox::Yes | QMessageBox::No, QMessageBox::No);
    if (reply == QMessageBox::Yes) {
        emit forceTakeControlRequested();
    }
}

void LocalControlPage::onYieldToEcrClicked()
{
    if (m_model->currentControl() != CONTROL_LOCAL) {
        QMessageBox::information(this, tr("提示"), tr("当前不在机旁控制"));
        return;
    }
    QMessageBox::StandardButton reply = QMessageBox::question(
        this, tr("交出控制权"),
        tr("确认将控制权交出给集控室？"),
        QMessageBox::Yes | QMessageBox::No, QMessageBox::No);
    if (reply == QMessageBox::Yes) {
        emit yieldToEcrRequested();
    }
}

void LocalControlPage::onYieldToBridgeClicked()
{
    if (m_model->currentControl() != CONTROL_LOCAL) {
        QMessageBox::information(this, tr("提示"), tr("当前不在机旁控制"));
        return;
    }
    QMessageBox::StandardButton reply = QMessageBox::question(
        this, tr("交出控制权"),
        tr("确认将控制权交出给驾驶台？"),
        QMessageBox::Yes | QMessageBox::No, QMessageBox::No);
    if (reply == QMessageBox::Yes) {
        emit yieldToBridgeRequested();
    }
}

void LocalControlPage::onStartClicked()
{
    if (m_model->currentControl() != CONTROL_LOCAL) {
        QMessageBox::information(this, tr("提示"), tr("不在机旁控制模式，无法操作"));
        return;
    }
    emit startRequested();
}

void LocalControlPage::onStopClicked()
{
    if (m_model->currentControl() != CONTROL_LOCAL) {
        QMessageBox::information(this, tr("提示"), tr("不在机旁控制模式，无法操作"));
        return;
    }
    emit stopRequested();
}

void LocalControlPage::onAheadClicked()
{
    if (m_model->currentControl() != CONTROL_LOCAL) {
        QMessageBox::information(this, tr("提示"), tr("不在机旁控制模式，无法操作"));
        return;
    }
    emit aheadRequested();
}

void LocalControlPage::onAsternClicked()
{
    if (m_model->currentControl() != CONTROL_LOCAL) {
        QMessageBox::information(this, tr("提示"), tr("不在机旁控制模式，无法操作"));
        return;
    }
    emit asternRequested();
}

void LocalControlPage::onEmergencyStopClicked()
{
    auto flags = m_model->systemFlags();
    if (flags.emergencyStop) {
        QMessageBox::StandardButton reply = QMessageBox::question(
            this, tr("紧急停车复位"),
            tr("复位紧急停车？"),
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

void LocalControlPage::onReturnClicked()
{
    emit returnHomeRequested();
}

// ============================================================
// 状态更新
// ============================================================
void LocalControlPage::onControlPositionChanged(ControlPosition pos)
{
    updateControlState();
}

void LocalControlPage::onSystemFlagsChanged()
{
    auto flags = m_model->systemFlags();

    if (flags.emergencyStop) {
        m_lblEngineStatus->setText(tr("主机状态: 紧急停车"));
        m_lblEngineStatus->setStyleSheet(
            "background-color: #f00; color: white; border: 1px solid #555;"
            "padding: 6px; font-size: 11px; font-weight: bold; border-radius: 4px;");
    } else if (flags.engineReady && flags.systemReady) {
        m_lblEngineStatus->setText(tr("主机状态: 运行就绪"));
        m_lblEngineStatus->setStyleSheet(
            "background-color: #4CAF50; color: white; border: 1px solid #555;"
            "padding: 6px; font-size: 11px; font-weight: bold; border-radius: 4px;");
    } else {
        m_lblEngineStatus->setText(tr("主机状态: 待机"));
        m_lblEngineStatus->setStyleSheet(
            "background-color: #333; color: #aaa; border: 1px solid #555;"
            "padding: 6px; font-size: 11px; border-radius: 4px;");
    }
}

void LocalControlPage::updateControlState()
{
    ControlPosition ctrl = m_model->currentControl();
    bool isLocal = (ctrl == CONTROL_LOCAL);

    switch (ctrl) {
    case CONTROL_BRIDGE:
        m_lblControlStatus->setText(tr("当前: 驾驶台控制"));
        m_lblControlStatus->setStyleSheet(
            "background-color: #4CAF50; color: white; border: 1px solid #555;"
            "padding: 6px; font-weight: bold; font-size: 12px; border-radius: 4px;");
        break;
    case CONTROL_ECR:
        m_lblControlStatus->setText(tr("当前: 集控室控制"));
        m_lblControlStatus->setStyleSheet(
            "background-color: #FF9800; color: white; border: 1px solid #555;"
            "padding: 6px; font-weight: bold; font-size: 12px; border-radius: 4px;");
        break;
    case CONTROL_LOCAL:
        m_lblControlStatus->setText(tr("当前: 机旁控制"));
        m_lblControlStatus->setStyleSheet(
            "background-color: #9E9E9E; color: white; border: 1px solid #555;"
            "padding: 6px; font-weight: bold; font-size: 12px; border-radius: 4px;");
        break;
    }

    // 根据控制位置启用/禁用控制按钮
    QString enabledStyle;
    QString disabledStyle;

    // 起动/停车/换向按钮
    if (isLocal) {
        m_btnStart->setEnabled(true);
        m_btnStop->setEnabled(true);
        m_btnAhead->setEnabled(true);
        m_btnAstern->setEnabled(true);
    } else {
        m_btnStart->setEnabled(false);
        m_btnStop->setEnabled(false);
        m_btnAhead->setEnabled(false);
        m_btnAstern->setEnabled(false);
    }

    // 交出按钮只在机旁控制时可用
    m_btnYieldToEcr->setEnabled(isLocal);
    m_btnYieldToBridge->setEnabled(isLocal);
}

void LocalControlPage::retranslateUi()
{
    m_btnForceTakeControl->setText(tr("强制取得控制权"));
    m_btnYieldToEcr->setText(tr("交出给集控室"));
    m_btnYieldToBridge->setText(tr("交出给驾驶台"));
    m_btnStart->setText(tr("起动\nSTART"));
    m_btnStop->setText(tr("停车\nSTOP"));
    m_btnAhead->setText(tr("正车\nAHEAD"));
    m_btnAstern->setText(tr("倒车\nASTERN"));
    m_btnEmergencyStop->setText(tr("紧急停车\nEMERGENCY STOP"));
    m_btnReturn->setText(tr("返回"));
}
