#include "ecr_engine_page.h"
#include "src/core/engine_data.h"

#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QGridLayout>
#include <QGroupBox>
#include <QPushButton>

EcrEnginePage::EcrEnginePage(EngineDataModel *model, QWidget *parent)
    : QWidget(parent)
    , m_model(model)
{
    setupUi();
    connect(m_model, &EngineDataModel::rpmChanged, this, &EcrEnginePage::onRpmChanged);
    connect(m_model, &EngineDataModel::fuelIndexChanged, this, &EcrEnginePage::onFuelIndexChanged);
    connect(m_model, &EngineDataModel::airPressureChanged, this, &EcrEnginePage::onAirPressureChanged);
    connect(m_model, &EngineDataModel::gearChanged, this, &EcrEnginePage::onGearChanged);
    connect(m_model, &EngineDataModel::controlPositionChanged, this, &EcrEnginePage::onControlPositionChanged);
    connect(m_model, &EngineDataModel::systemFlagsChanged, this, &EcrEnginePage::onSystemFlagsChanged);
    updateDisplays();
}

void EcrEnginePage::setupUi()
{
    setStyleSheet("background-color: #4b5861;");

    QVBoxLayout *mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(10, 10, 10, 10);
    mainLayout->setSpacing(10);

    // 标题
    QLabel *title = new QLabel(tr("主机参数 - Engine Parameters"));
    title->setStyleSheet("color: white; font-weight: bold; font-size: 14px; border: none;");
    title->setAlignment(Qt::AlignCenter);
    mainLayout->addWidget(title);

    // ===================== 转速区域 =====================
    QGroupBox *rpmGroup = new QGroupBox(tr("转速 (RPM)"));
    rpmGroup->setStyleSheet(
        "QGroupBox { color: white; font-weight: bold; border: 2px solid #666;"
        "border-radius: 5px; margin-top: 10px; padding-top: 15px; }"
        "QGroupBox::title { subcontrol-origin: margin; left: 10px; }");

    QVBoxLayout *rpmLayout = new QVBoxLayout(rpmGroup);
    rpmLayout->setSpacing(6);

    // 实际转速
    QHBoxLayout *currentRpmLayout = new QHBoxLayout();
    QLabel *lblCurrentTitle = new QLabel(tr("实际转速:"));
    lblCurrentTitle->setStyleSheet("color: #aaa; font-size: 11px;");
    lblCurrentTitle->setMinimumWidth(80);
    m_lblCurrentRpm = new QLabel("0 rpm");
    m_lblCurrentRpm->setStyleSheet("color: #0f0; font-size: 16px; font-weight: bold;");
    currentRpmLayout->addWidget(lblCurrentTitle);
    currentRpmLayout->addWidget(m_lblCurrentRpm);
    currentRpmLayout->addStretch();
    rpmLayout->addLayout(currentRpmLayout);

    // 转速进度条
    m_barRpm = new QProgressBar();
    m_barRpm->setRange(-120, 120);
    m_barRpm->setValue(0);
    m_barRpm->setTextVisible(false);
    m_barRpm->setMinimumHeight(20);
    m_barRpm->setStyleSheet(
        "QProgressBar { background-color: #333; border: 1px solid #555; border-radius: 3px; }"
        "QProgressBar::chunk { background-color: #2196F3; }");
    rpmLayout->addWidget(m_barRpm);

    // 设定转速
    QHBoxLayout *setpointRpmLayout = new QHBoxLayout();
    QLabel *lblSetpointTitle = new QLabel(tr("设定转速:"));
    lblSetpointTitle->setStyleSheet("color: #aaa; font-size: 11px;");
    lblSetpointTitle->setMinimumWidth(80);
    m_lblSetpointRpm = new QLabel("0 rpm");
    m_lblSetpointRpm->setStyleSheet("color: #FFD700; font-size: 14px; font-weight: bold;");
    setpointRpmLayout->addWidget(lblSetpointTitle);
    setpointRpmLayout->addWidget(m_lblSetpointRpm);
    setpointRpmLayout->addStretch();
    rpmLayout->addLayout(setpointRpmLayout);

    // 转速方向
    QHBoxLayout *dirLayout = new QHBoxLayout();
    QLabel *lblDirTitle = new QLabel(tr("转向:"));
    lblDirTitle->setStyleSheet("color: #aaa; font-size: 11px;");
    lblDirTitle->setMinimumWidth(80);
    m_lblRpmDirection = new QLabel(tr("停车"));
    m_lblRpmDirection->setStyleSheet("color: white; font-size: 12px; font-weight: bold;");
    dirLayout->addWidget(lblDirTitle);
    dirLayout->addWidget(m_lblRpmDirection);
    dirLayout->addStretch();
    rpmLayout->addLayout(dirLayout);

    mainLayout->addWidget(rpmGroup);

    // ===================== 燃油和空气 =====================
    QHBoxLayout *midLayout = new QHBoxLayout();
    midLayout->setSpacing(10);

    // 燃油指数
    QGroupBox *fuelGroup = new QGroupBox(tr("燃油指数"));
    fuelGroup->setStyleSheet(
        "QGroupBox { color: white; font-weight: bold; border: 2px solid #666;"
        "border-radius: 5px; margin-top: 10px; padding-top: 15px; }"
        "QGroupBox::title { subcontrol-origin: margin; left: 10px; }");

    QVBoxLayout *fuelLayout = new QVBoxLayout(fuelGroup);
    fuelLayout->setSpacing(6);

    m_lblFuelDetail = new QLabel("0 %");
    m_lblFuelDetail->setStyleSheet("color: #0f0; font-size: 20px; font-weight: bold;");
    m_lblFuelDetail->setAlignment(Qt::AlignCenter);
    fuelLayout->addWidget(m_lblFuelDetail);

    m_barFuel = new QProgressBar();
    m_barFuel->setRange(0, 100);
    m_barFuel->setValue(0);
    m_barFuel->setTextVisible(false);
    m_barFuel->setMinimumHeight(20);
    m_barFuel->setStyleSheet(
        "QProgressBar { background-color: #333; border: 1px solid #555; border-radius: 3px; }"
        "QProgressBar::chunk { background-color: #4CAF50; }");
    fuelLayout->addWidget(m_barFuel);

    midLayout->addWidget(fuelGroup);

    // 起动空气压力
    QGroupBox *airGroup = new QGroupBox(tr("起动空气压力"));
    airGroup->setStyleSheet(
        "QGroupBox { color: white; font-weight: bold; border: 2px solid #666;"
        "border-radius: 5px; margin-top: 10px; padding-top: 15px; }"
        "QGroupBox::title { subcontrol-origin: margin; left: 10px; }");

    QVBoxLayout *airLayout = new QVBoxLayout(airGroup);
    airLayout->setSpacing(6);

    m_lblStartAirDetail = new QLabel("30 bar");
    m_lblStartAirDetail->setStyleSheet("color: #0f0; font-size: 20px; font-weight: bold;");
    m_lblStartAirDetail->setAlignment(Qt::AlignCenter);
    airLayout->addWidget(m_lblStartAirDetail);

    m_barAir = new QProgressBar();
    m_barAir->setRange(0, 40);
    m_barAir->setValue(30);
    m_barAir->setTextVisible(false);
    m_barAir->setMinimumHeight(20);
    m_barAir->setStyleSheet(
        "QProgressBar { background-color: #333; border: 1px solid #555; border-radius: 3px; }"
        "QProgressBar::chunk { background-color: #FF9800; }");
    airLayout->addWidget(m_barAir);

    midLayout->addWidget(airGroup);

    mainLayout->addLayout(midLayout);

    // ===================== 状态信息 =====================
    QGroupBox *stateGroup = new QGroupBox(tr("主机状态"));
    stateGroup->setStyleSheet(
        "QGroupBox { color: white; font-weight: bold; border: 2px solid #666;"
        "border-radius: 5px; margin-top: 10px; padding-top: 15px; }"
        "QGroupBox::title { subcontrol-origin: margin; left: 10px; }");

    QGridLayout *stateGrid = new QGridLayout(stateGroup);
    stateGrid->setSpacing(8);

    QLabel *lblGearTitle = new QLabel(tr("车钟挡位:"));
    lblGearTitle->setStyleSheet("color: #aaa; font-size: 11px;");
    m_lblGear = new QLabel(tr("停车"));
    m_lblGear->setStyleSheet("color: white; font-size: 12px; font-weight: bold;");

    QLabel *lblCtrlTitle = new QLabel(tr("控制位置:"));
    lblCtrlTitle->setStyleSheet("color: #aaa; font-size: 11px;");
    m_lblControlPos = new QLabel(tr("集控室"));
    m_lblControlPos->setStyleSheet("color: #FF9800; font-size: 12px; font-weight: bold;");

    QLabel *lblStateTitle = new QLabel(tr("主机状态:"));
    lblStateTitle->setStyleSheet("color: #aaa; font-size: 11px;");
    m_lblEngineState = new QLabel(tr("待机"));
    m_lblEngineState->setStyleSheet("color: white; font-size: 12px; font-weight: bold;");

    stateGrid->addWidget(lblGearTitle, 0, 0);
    stateGrid->addWidget(m_lblGear, 0, 1);
    stateGrid->addWidget(lblCtrlTitle, 1, 0);
    stateGrid->addWidget(m_lblControlPos, 1, 1);
    stateGrid->addWidget(lblStateTitle, 2, 0);
    stateGrid->addWidget(m_lblEngineState, 2, 1);

    mainLayout->addWidget(stateGroup);

    // ===================== 返回按钮 =====================
    QHBoxLayout *btnLayout = new QHBoxLayout();
    btnLayout->addStretch();

    m_btnReturn = new QPushButton(tr("返回"));
    m_btnReturn->setMinimumSize(100, 36);
    m_btnReturn->setCursor(Qt::PointingHandCursor);
    m_btnReturn->setAutoDefault(false);
    m_btnReturn->setStyleSheet(
        "QPushButton { background-color: #666; color: white;"
        "border: 2px solid #444; font-weight: bold; font-size: 11px; }"
        "QPushButton:hover { background-color: #888; }");
    connect(m_btnReturn, &QPushButton::clicked, this, &EcrEnginePage::onReturnClicked);

    btnLayout->addWidget(m_btnReturn);
    btnLayout->addStretch();
    mainLayout->addLayout(btnLayout);
}

void EcrEnginePage::onRpmChanged(int current, int setpoint)
{
    m_lblCurrentRpm->setText(QString("%1 rpm").arg(current));
    m_lblSetpointRpm->setText(QString("%1 rpm").arg(setpoint));
    m_barRpm->setValue(current);

    // 更新转速方向
    if (current > 0) {
        m_lblRpmDirection->setText(tr("正车"));
        m_lblRpmDirection->setStyleSheet("color: #4CAF50; font-size: 12px; font-weight: bold;");
    } else if (current < 0) {
        m_lblRpmDirection->setText(tr("倒车"));
        m_lblRpmDirection->setStyleSheet("color: #f44336; font-size: 12px; font-weight: bold;");
    } else {
        m_lblRpmDirection->setText(tr("停车"));
        m_lblRpmDirection->setStyleSheet("color: white; font-size: 12px; font-weight: bold;");
    }
}

void EcrEnginePage::onFuelIndexChanged(int idx)
{
    m_lblFuelDetail->setText(QString("%1 %").arg(idx));
    m_barFuel->setValue(idx);
}

void EcrEnginePage::onAirPressureChanged(int bar)
{
    m_lblStartAirDetail->setText(QString("%1 bar").arg(bar));
    m_barAir->setValue(bar);
}

void EcrEnginePage::onGearChanged(TelegraphGear gear)
{
    m_lblGear->setText(gearNameCN(gear));
}

void EcrEnginePage::onControlPositionChanged(ControlPosition pos)
{
    switch (pos) {
    case CONTROL_BRIDGE:
        m_lblControlPos->setText(tr("驾驶台"));
        m_lblControlPos->setStyleSheet("color: #4CAF50; font-size: 12px; font-weight: bold;");
        break;
    case CONTROL_ECR:
        m_lblControlPos->setText(tr("集控室"));
        m_lblControlPos->setStyleSheet("color: #FF9800; font-size: 12px; font-weight: bold;");
        break;
    case CONTROL_LOCAL:
        m_lblControlPos->setText(tr("机旁"));
        m_lblControlPos->setStyleSheet("color: #9E9E9E; font-size: 12px; font-weight: bold;");
        break;
    }
}

void EcrEnginePage::onSystemFlagsChanged()
{
    auto flags = m_model->systemFlags();

    if (flags.emergencyStop) {
        m_lblEngineState->setText(tr("紧急停车"));
        m_lblEngineState->setStyleSheet("color: #f44336; font-size: 12px; font-weight: bold;");
    } else if (flags.engineReady && flags.systemReady) {
        m_lblEngineState->setText(tr("运行就绪"));
        m_lblEngineState->setStyleSheet("color: #4CAF50; font-size: 12px; font-weight: bold;");
    } else {
        m_lblEngineState->setText(tr("待机"));
        m_lblEngineState->setStyleSheet("color: white; font-size: 12px; font-weight: bold;");
    }
}

void EcrEnginePage::onReturnClicked()
{
    emit returnHomeRequested();
}

void EcrEnginePage::updateDisplays()
{
    onRpmChanged(m_model->currentRpm(), m_model->setpointRpm());
    onFuelIndexChanged(m_model->fuelIndex());
    onAirPressureChanged(m_model->startAirPressure());
    onGearChanged(m_model->currentGear());
    onControlPositionChanged(m_model->currentControl());
    onSystemFlagsChanged();
}

void EcrEnginePage::retranslateUi()
{
    m_lblCurrentRpm->setText(QString("%1 rpm").arg(m_model->currentRpm()));
    m_lblSetpointRpm->setText(QString("%1 rpm").arg(m_model->setpointRpm()));
    m_lblFuelDetail->setText(QString("%1 %").arg(m_model->fuelIndex()));
    m_lblStartAirDetail->setText(QString("%1 bar").arg(m_model->startAirPressure()));
    m_lblGear->setText(gearNameCN(m_model->currentGear()));
    m_btnReturn->setText(tr("返回"));
}
