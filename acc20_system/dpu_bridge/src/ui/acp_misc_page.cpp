/*
 * @file acp_misc_page.cpp
 * @brief 杂项页面实现
 *
 * 调光、灯测试、报警测试、系统信息
 */
#include "acp_misc_page.h"
#include "../core/bridge_controller.h"
#include <QHBoxLayout>

AcpMiscPage::AcpMiscPage(BridgeController *controller, QWidget *parent)
    : QWidget(parent)
    , m_controller(controller)
{
    setStyleSheet("background-color: #4b5861; color: white;");

    QVBoxLayout *layout = new QVBoxLayout(this);
    layout->setSpacing(6);

    m_titleLabel = new QLabel(tr("Misc Menu"), this);
    m_titleLabel->setFont(QFont("Arial", 14, QFont::Bold));
    m_titleLabel->setStyleSheet("color: white; padding: 8px;");
    layout->addWidget(m_titleLabel);

    // 调光
    m_dimLabel = new QLabel(tr("-- Dimming --"), this);
    m_dimLabel->setStyleSheet("color: #aaa; font-size: 11px;");
    layout->addWidget(m_dimLabel);

    QHBoxLayout *dimLayout = new QHBoxLayout();
    m_dimmingSlider = new QSlider(Qt::Horizontal, this);
    m_dimmingSlider->setRange(10, 100);
    m_dimmingSlider->setValue(80);
    m_dimmingSlider->setStyleSheet(
        "QSlider::groove:horizontal { height: 6px; background: #555; border-radius: 3px; }"
        "QSlider::handle:horizontal { width: 18px; height: 18px; background: #0f0; "
        "border-radius: 9px; margin: -6px 0; }");
    QLabel *dimVal = new QLabel("80%", this);
    dimVal->setStyleSheet("color: #0f0; min-width: 40px;");
    connect(m_dimmingSlider, &QSlider::valueChanged, this, [dimVal, this](int v) {
        dimVal->setText(QString::number(v) + "%");
        emit dimmingChanged(v);
    });
    dimLayout->addWidget(m_dimmingSlider);
    dimLayout->addWidget(dimVal);
    layout->addLayout(dimLayout);

    // 测试按钮
    m_testLabel = new QLabel(tr("-- Tests --"), this);
    m_testLabel->setStyleSheet("color: #aaa; font-size: 11px;");
    layout->addWidget(m_testLabel);

    QHBoxLayout *testLayout = new QHBoxLayout();
    auto makeTestBtn = [this](const QString &text) {
        QPushButton *btn = new QPushButton(text, this);
        btn->setMinimumHeight(32);
        btn->setCursor(Qt::PointingHandCursor);
        btn->setAutoDefault(false);
        btn->setStyleSheet(
            "QPushButton { background-color: #333; color: white; "
            "border: 2px solid #555; border-radius: 6px; }"
            "QPushButton:hover { background-color: #555; }");
        return btn;
    };

    m_lampBtn = makeTestBtn(tr("Lamp Test"));
    m_alarmBtn = makeTestBtn(tr("Alarm Test"));
    connect(m_lampBtn, &QPushButton::clicked, this, &AcpMiscPage::lampTestRequested);
    connect(m_alarmBtn, &QPushButton::clicked, this, &AcpMiscPage::alarmTestRequested);
    testLayout->addWidget(m_lampBtn);
    testLayout->addWidget(m_alarmBtn);
    layout->addLayout(testLayout);

    // 系统信息
    m_infoLabel = new QLabel(tr("-- System Info --"), this);
    m_infoLabel->setStyleSheet("color: #aaa; font-size: 11px;");
    layout->addWidget(m_infoLabel);

    m_sysInfoLabel = new QLabel(
        tr("DpuBridge v1.0\n"
        "Target: AC C20 Bridge DPU (NODE_ACP = 0x0A)\n"
        "Qt 6.x / C++17\n"
        "CAN + Modbus RTU"), this);
    m_sysInfoLabel->setStyleSheet("color: #ccc; padding: 4px; font-size: 10px;");
    layout->addWidget(m_sysInfoLabel);

    layout->addStretch();

    // 返回按钮
    m_returnButton = new QPushButton(tr("Return Home"), this);
    m_returnButton->setStyleSheet(
        "QPushButton { background-color: #333; color: white; border: 2px solid #555; "
        "border-radius: 6px; padding: 6px; font-weight: bold; }"
        "QPushButton:hover { background-color: #555; }");
    connect(m_returnButton, &QPushButton::clicked, this, &AcpMiscPage::returnHomeRequested);
    layout->addWidget(m_returnButton);

    m_hintLabel = new QLabel(tr("Press HOME to return"), this);
    m_hintLabel->setStyleSheet("color: #888; font-size: 9px; padding: 4px;");
    m_hintLabel->setAlignment(Qt::AlignCenter);
    layout->addWidget(m_hintLabel);
}

void AcpMiscPage::retranslateUi()
{
    m_titleLabel->setText(tr("Misc Menu"));
    m_dimLabel->setText(tr("-- Dimming --"));
    m_testLabel->setText(tr("-- Tests --"));
    m_infoLabel->setText(tr("-- System Info --"));
    m_lampBtn->setText(tr("Lamp Test"));
    m_alarmBtn->setText(tr("Alarm Test"));
    m_sysInfoLabel->setText(
        tr("DpuBridge v1.0\n"
        "Target: AC C20 Bridge DPU (NODE_ACP = 0x0A)\n"
        "Qt 6.x / C++17\n"
        "CAN + Modbus RTU"));
    m_returnButton->setText(tr("Return Home"));
    m_hintLabel->setText(tr("Press HOME to return"));
}
