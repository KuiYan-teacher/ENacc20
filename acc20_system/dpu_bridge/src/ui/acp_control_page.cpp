/*
 * @file acp_control_page.cpp
 * @brief 控制页面实现
 *
 * 显示当前控制位置、挡位、副车钟状态，提供控制权请求按钮
 */
#include "acp_control_page.h"
#include "engine_data.h"
#include <QPushButton>

AcpControlPage::AcpControlPage(EngineDataModel *model, QWidget *parent)
    : QWidget(parent)
    , m_model(model)
{
    setStyleSheet("background-color: #4b5861; color: white;");

    QVBoxLayout *layout = new QVBoxLayout(this);
    layout->setSpacing(8);

    m_titleLabel = new QLabel(tr("Control Position / B&W Modes"), this);
    m_titleLabel->setFont(QFont("Arial", 14, QFont::Bold));
    m_titleLabel->setStyleSheet("color: white; padding: 8px;");
    layout->addWidget(m_titleLabel);

    // 当前控制位置
    m_currentLabel = new QLabel(tr("Current: --"), this);
    m_currentLabel->setStyleSheet("color: #0f0; font-size: 16px; font-weight: bold; padding: 8px;");
    layout->addWidget(m_currentLabel);

    m_gearLabel = new QLabel(tr("Gear: --"), this);
    m_gearLabel->setStyleSheet("color: #ffcc00; font-size: 14px; padding: 4px;");
    layout->addWidget(m_gearLabel);

    m_auxLabel = new QLabel(tr("Aux State: --"), this);
    m_auxLabel->setStyleSheet("color: #ccc; padding: 4px;");
    layout->addWidget(m_auxLabel);

    m_setpointLabel = new QLabel(tr("Setpoint: -- rpm"), this);
    m_setpointLabel->setStyleSheet("color: #0f0; padding: 4px;");
    layout->addWidget(m_setpointLabel);

    // 分隔
    m_sepLabel = new QLabel(tr("-- Request Control --"), this);
    m_sepLabel->setStyleSheet("color: #aaa; font-size: 11px;");
    layout->addWidget(m_sepLabel);

    // 控制权请求按钮
    auto makeCtrlBtn = [this](const QString &text) {
        QPushButton *btn = new QPushButton(text, this);
        btn->setMinimumHeight(36);
        btn->setCursor(Qt::PointingHandCursor);
        btn->setAutoDefault(false);
        btn->setStyleSheet(
            "QPushButton { background-color: #333; color: white; "
            "border: 2px solid #555; border-radius: 6px; font-weight: bold; }"
            "QPushButton:hover { background-color: #555; }");
        return btn;
    };

    m_btnBridge = makeCtrlBtn(tr("Request Bridge Control"));
    m_btnEcr = makeCtrlBtn(tr("Request ECR Control"));
    m_btnLocal = makeCtrlBtn(tr("Request Local Control"));

    connect(m_btnBridge, &QPushButton::clicked, this, [this]() {
        emit requestControlChange(CONTROL_BRIDGE);
    });
    connect(m_btnEcr, &QPushButton::clicked, this, [this]() {
        emit requestControlChange(CONTROL_ECR);
    });
    connect(m_btnLocal, &QPushButton::clicked, this, [this]() {
        emit requestControlChange(CONTROL_LOCAL);
    });

    layout->addWidget(m_btnBridge);
    layout->addWidget(m_btnEcr);
    layout->addWidget(m_btnLocal);
    layout->addStretch();

    // 返回按钮
    m_returnButton = new QPushButton(tr("Return Home"), this);
    m_returnButton->setStyleSheet(
        "QPushButton { background-color: #333; color: white; border: 2px solid #555; border-radius: 6px; padding: 6px; font-weight: bold; }"
        "QPushButton:hover { background-color: #555; }");
    connect(m_returnButton, &QPushButton::clicked, this, &AcpControlPage::returnHomeRequested);
    layout->addWidget(m_returnButton);

    m_hintLabel = new QLabel(tr("Press HOME to return"), this);
    m_hintLabel->setStyleSheet("color: #888; font-size: 9px; padding: 4px;");
    m_hintLabel->setAlignment(Qt::AlignCenter);
    layout->addWidget(m_hintLabel);

    connect(m_model, &EngineDataModel::controlPositionChanged, this, &AcpControlPage::refresh);
    connect(m_model, &EngineDataModel::gearChanged, this, &AcpControlPage::refresh);
    connect(m_model, &EngineDataModel::rpmChanged, this, &AcpControlPage::refresh);
    refresh();
}

void AcpControlPage::refresh()
{
    ControlPosition pos = m_model->currentControl();
    QString posStr;
    switch (pos) {
    case CONTROL_BRIDGE: posStr = tr("BRIDGE (Bridge)"); break;
    case CONTROL_ECR:    posStr = tr("ECR (Engine Control Room)"); break;
    case CONTROL_LOCAL:  posStr = tr("LOCAL (Engine Side)"); break;
    }
    m_currentLabel->setText(tr("Current: ") + posStr);

    m_gearLabel->setText(tr("Gear: ") + gearNameCN(m_model->currentGear())
                       + " (" + gearNameShort(m_model->currentGear()) + ")");

    AuxTelegraphState aux = m_model->auxState();
    QString auxStr;
    switch (aux) {
    case AUX_NAV: auxStr = tr("At Sea (Navigation)"); break;
    case AUX_SBE: auxStr = tr("Stand By"); break;
    case AUX_FWE: auxStr = tr("FWE (Finished With Engine)"); break;
    }
    m_auxLabel->setText(tr("Aux State: ") + auxStr);

    m_setpointLabel->setText(tr("Setpoint: %1 rpm").arg(m_model->setpointRpm()));
}

void AcpControlPage::retranslateUi()
{
    m_titleLabel->setText(tr("Control Position / B&W Modes"));
    m_sepLabel->setText(tr("-- Request Control --"));
    m_btnBridge->setText(tr("Request Bridge Control"));
    m_btnEcr->setText(tr("Request ECR Control"));
    m_btnLocal->setText(tr("Request Local Control"));
    m_returnButton->setText(tr("Return Home"));
    m_hintLabel->setText(tr("Press HOME to return"));
    refresh();
}
