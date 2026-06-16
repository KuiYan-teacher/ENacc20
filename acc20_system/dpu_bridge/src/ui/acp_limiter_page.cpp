/*
 * @file acp_limiter_page.cpp
 * @brief 限制器页面实现
 *
 * 显示转速限制参数和主机运行状态
 */
#include "acp_limiter_page.h"
#include "engine_data.h"
#include <QPushButton>

AcpLimiterPage::AcpLimiterPage(EngineDataModel *model, QWidget *parent)
    : QWidget(parent)
    , m_model(model)
{
    setStyleSheet("background-color: #4b5861; color: white;");

    QVBoxLayout *layout = new QVBoxLayout(this);
    layout->setSpacing(8);

    m_titleLabel = new QLabel(tr("Limiters / Engine State"), this);
    m_titleLabel->setFont(QFont("Arial", 14, QFont::Bold));
    m_titleLabel->setStyleSheet("color: white; padding: 8px;");
    layout->addWidget(m_titleLabel);

    // 转速限制
    m_section1Label = new QLabel(tr("-- RPM Limits --"), this);
    m_section1Label->setStyleSheet("color: #aaa; font-size: 11px;");
    layout->addWidget(m_section1Label);

    QGridLayout *grid = new QGridLayout();
    grid->setSpacing(6);
    auto addRow = [&](int r, const QString &name, QLabel *&nameLbl, QLabel *&val) {
        nameLbl = new QLabel(name, this);
        nameLbl->setStyleSheet("color: #ccc;");
        val = new QLabel("--", this);
        val->setStyleSheet("color: #0f0; font-weight: bold;");
        grid->addWidget(nameLbl, r, 0);
        grid->addWidget(val, r, 1);
    };
    addRow(0, tr("Min RPM:"), m_minRpmLabel, m_lblMinRpm);
    addRow(1, tr("Max RPM:"), m_maxRpmLabel, m_lblMaxRpm);
    addRow(2, tr("Critical Low:"), m_criticalLowLabel, m_lblCriticalLow);
    addRow(3, tr("Critical High:"), m_criticalHighLabel, m_lblCriticalHigh);
    layout->addLayout(grid);

    // 主机状态
    m_section2Label = new QLabel(tr("-- Engine State --"), this);
    m_section2Label->setStyleSheet("color: #aaa; font-size: 11px;");
    layout->addWidget(m_section2Label);

    m_lblEngineState = new QLabel(tr("State: --"), this);
    m_lblEngineState->setStyleSheet("color: #0f0; font-weight: bold; padding: 4px;");
    layout->addWidget(m_lblEngineState);

    m_lblStartBlock = new QLabel(tr("Start Block: --"), this);
    m_lblStartBlock->setStyleSheet("color: #0f0; padding: 4px;");
    layout->addWidget(m_lblStartBlock);

    layout->addStretch();

    // 返回按钮
    m_returnButton = new QPushButton(tr("Return Home"), this);
    m_returnButton->setStyleSheet(
        "QPushButton { background-color: #333; color: white; border: 2px solid #555; border-radius: 6px; padding: 6px; font-weight: bold; }"
        "QPushButton:hover { background-color: #555; }");
    connect(m_returnButton, &QPushButton::clicked, this, &AcpLimiterPage::returnHomeRequested);
    layout->addWidget(m_returnButton);

    m_hintLabel = new QLabel(tr("Press HOME to return"), this);
    m_hintLabel->setStyleSheet("color: #888; font-size: 9px; padding: 4px;");
    m_hintLabel->setAlignment(Qt::AlignCenter);
    layout->addWidget(m_hintLabel);

    connect(m_model, &EngineDataModel::systemFlagsChanged, this, &AcpLimiterPage::refresh);
    connect(m_model, &EngineDataModel::rpmLimitsChanged, this, &AcpLimiterPage::refresh);
    refresh();
}

void AcpLimiterPage::refresh()
{
    m_lblMinRpm->setText(QString::number(m_model->minRpmLimit()));
    m_lblMaxRpm->setText(QString::number(m_model->maxRpmLimit()));
    m_lblCriticalLow->setText(QString::number(m_model->criticalRpmLow()));
    m_lblCriticalHigh->setText(QString::number(m_model->criticalRpmHigh()));

    auto flags = m_model->systemFlags();
    QStringList stateParts;
    if (flags.emergencyStop) stateParts << tr("EM STOP");
    else if (flags.shutDownActive) stateParts << tr("SHUT DOWN");
    else if (flags.slowDownActive) stateParts << tr("SLOW DOWN");
    else if (flags.engineReady) stateParts << tr("Engine Ready");
    else stateParts << tr("Not Ready");

    if (flags.atSea) stateParts << tr("At Sea");
    m_lblEngineState->setText(tr("State: ") + stateParts.join(", "));

    m_lblStartBlock->setText(flags.startLocked ? tr("Start Block: ACTIVE") : tr("Start Block: CLEAR"));
    m_lblStartBlock->setStyleSheet(flags.startLocked
        ? "color: #ff9800; padding: 4px; font-weight: bold;"
        : "color: #0f0; padding: 4px;");
}

void AcpLimiterPage::retranslateUi()
{
    m_titleLabel->setText(tr("Limiters / Engine State"));
    m_section1Label->setText(tr("-- RPM Limits --"));
    m_section2Label->setText(tr("-- Engine State --"));
    m_minRpmLabel->setText(tr("Min RPM:"));
    m_maxRpmLabel->setText(tr("Max RPM:"));
    m_criticalLowLabel->setText(tr("Critical Low:"));
    m_criticalHighLabel->setText(tr("Critical High:"));
    m_returnButton->setText(tr("Return Home"));
    m_hintLabel->setText(tr("Press HOME to return"));
    refresh();
}
