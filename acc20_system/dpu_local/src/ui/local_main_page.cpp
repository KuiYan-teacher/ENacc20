#include "local_main_page.h"
#include "src/core/engine_data.h"

#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QGridLayout>
#include <QGroupBox>

LocalMainPage::LocalMainPage(EngineDataModel *model, QWidget *parent)
    : QWidget(parent)
    , m_model(model)
{
    setupUi();

    // 连接数据模型信号
    connect(m_model, &EngineDataModel::rpmChanged, this, &LocalMainPage::onRpmChanged);
    connect(m_model, &EngineDataModel::fuelIndexChanged, this, &LocalMainPage::onFuelIndexChanged);
    connect(m_model, &EngineDataModel::airPressureChanged, this, &LocalMainPage::onAirPressureChanged);
    connect(m_model, &EngineDataModel::gearChanged, this, &LocalMainPage::onGearChanged);
    connect(m_model, &EngineDataModel::controlPositionChanged, this, &LocalMainPage::onControlPositionChanged);
    connect(m_model, &EngineDataModel::systemFlagsChanged, this, &LocalMainPage::onSystemFlagsChanged);
    connect(m_model, &EngineDataModel::alarmListChanged, this, &LocalMainPage::onAlarmListChanged);

    updateDisplays();
}

void LocalMainPage::setupUi()
{
    setStyleSheet("background-color: #4b5861;");

    QVBoxLayout *mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(10, 10, 10, 10);
    mainLayout->setSpacing(10);

    // 标题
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

    // 转速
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

    // 挡位和方向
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

    // 燃油和空气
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

    mainLayout->addStretch();
}

// ============================================================
// 数据更新
// ============================================================
void LocalMainPage::onRpmChanged(int current, int setpoint)
{
    m_lblCurrentRpm->setText(QString("%1 rpm").arg(current));
    m_lblSetpointRpm->setText(QString("%1 rpm").arg(setpoint));

    // 更新方向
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

    // 主机就绪
    m_lblEngineReady->setStyleSheet(
        QString("background-color: %1; color: %2; border: 1px solid #555;"
                "border-radius: 4px; font-size: 10px; font-weight: bold;")
        .arg(flags.engineReady ? "#4CAF50" : "#333")
        .arg(flags.engineReady ? "white" : "#555"));

    // 系统就绪
    m_lblSystemReady->setStyleSheet(
        QString("background-color: %1; color: %2; border: 1px solid #555;"
                "border-radius: 4px; font-size: 10px; font-weight: bold;")
        .arg(flags.systemReady ? "#4CAF50" : "#333")
        .arg(flags.systemReady ? "white" : "#555"));

    // 紧急停车
    m_lblEmergencyStop->setStyleSheet(
        QString("background-color: %1; color: %2; border: 1px solid #555;"
                "border-radius: 4px; font-size: 10px; font-weight: bold;")
        .arg(flags.emergencyStop ? "#ff0000" : "#333")
        .arg(flags.emergencyStop ? "white" : "#555"));

    // 错向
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
}
