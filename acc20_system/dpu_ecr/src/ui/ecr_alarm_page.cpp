#include "ecr_alarm_page.h"
#include "src/core/engine_data.h"

#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QDateTime>

EcrAlarmPage::EcrAlarmPage(EngineDataModel *model, QWidget *parent)
    : QWidget(parent)
    , m_model(model)
{
    setupUi();
    onAlarmListChanged();
}

void EcrAlarmPage::setupUi()
{
    setStyleSheet("background-color: #4b5861;");

    QVBoxLayout *mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(10, 10, 10, 10);
    mainLayout->setSpacing(8);

    // 标题
    QLabel *title = new QLabel(tr("报警管理 - Alarm Management"));
    title->setStyleSheet("color: white; font-weight: bold; font-size: 14px; border: none;");
    title->setAlignment(Qt::AlignCenter);
    mainLayout->addWidget(title);

    // 报警统计
    QHBoxLayout *statsLayout = new QHBoxLayout();
    statsLayout->setSpacing(10);

    m_lblAlarmCount = new QLabel(tr("活跃报警: 0"));
    m_lblAlarmCount->setStyleSheet(
        "background-color: #333; color: #0f0; border: 1px solid #555;"
        "padding: 4px 10px; font-size: 11px; font-weight: bold;");

    m_lblAlarmStatus = new QLabel(tr("状态: 正常"));
    m_lblAlarmStatus->setStyleSheet(
        "background-color: #333; color: #0f0; border: 1px solid #555;"
        "padding: 4px 10px; font-size: 11px; font-weight: bold;");

    statsLayout->addWidget(m_lblAlarmCount);
    statsLayout->addWidget(m_lblAlarmStatus);
    statsLayout->addStretch();
    mainLayout->addLayout(statsLayout);

    // 报警表格
    m_alarmTable = new QTableWidget(0, 5);
    m_alarmTable->setHorizontalHeaderLabels({
        tr("ID"), tr("报警名称"), tr("类型"), tr("状态"), tr("时间")
    });
    m_alarmTable->setStyleSheet(
        "QTableWidget { background-color: #333; color: white; gridline-color: #555;"
        "border: 1px solid #555; font-size: 10px; }"
        "QHeaderView::section { background-color: #555; color: white;"
        "border: 1px solid #444; padding: 4px; font-weight: bold; }"
        "QTableWidget::item:selected { background-color: #2196F3; }");
    m_alarmTable->horizontalHeader()->setStretchLastSection(true);
    m_alarmTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_alarmTable->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_alarmTable->verticalHeader()->setVisible(false);

    mainLayout->addWidget(m_alarmTable, 1);

    // 操作按钮
    QHBoxLayout *btnLayout = new QHBoxLayout();
    btnLayout->setSpacing(10);

    m_btnAcknowledge = new QPushButton(tr("确认报警"));
    m_btnAcknowledge->setMinimumHeight(36);
    m_btnAcknowledge->setCursor(Qt::PointingHandCursor);
    m_btnAcknowledge->setAutoDefault(false);
    m_btnAcknowledge->setStyleSheet(
        "QPushButton { background-color: #2196F3; color: white;"
        "border: 2px solid #1565C0; font-weight: bold; font-size: 11px; }"
        "QPushButton:hover { background-color: #42A5F5; }");

    m_btnCancelSlowdown = new QPushButton(tr("取消降速"));
    m_btnCancelSlowdown->setMinimumHeight(36);
    m_btnCancelSlowdown->setCursor(Qt::PointingHandCursor);
    m_btnCancelSlowdown->setAutoDefault(false);
    m_btnCancelSlowdown->setStyleSheet(
        "QPushButton { background-color: #FF9800; color: white;"
        "border: 2px solid #E65100; font-weight: bold; font-size: 11px; }"
        "QPushButton:hover { background-color: #FFA726; }");

    m_btnCancelShutdown = new QPushButton(tr("取消停车"));
    m_btnCancelShutdown->setMinimumHeight(36);
    m_btnCancelShutdown->setCursor(Qt::PointingHandCursor);
    m_btnCancelShutdown->setAutoDefault(false);
    m_btnCancelShutdown->setStyleSheet(
        "QPushButton { background-color: #f44336; color: white;"
        "border: 2px solid #c62828; font-weight: bold; font-size: 11px; }"
        "QPushButton:hover { background-color: #ef5350; }");

    m_btnReturn = new QPushButton(tr("返回"));
    m_btnReturn->setMinimumHeight(36);
    m_btnReturn->setCursor(Qt::PointingHandCursor);
    m_btnReturn->setAutoDefault(false);
    m_btnReturn->setStyleSheet(
        "QPushButton { background-color: #666; color: white;"
        "border: 2px solid #444; font-weight: bold; font-size: 11px; }"
        "QPushButton:hover { background-color: #888; }");

    connect(m_btnAcknowledge, &QPushButton::clicked, this, &EcrAlarmPage::onAcknowledgeClicked);
    connect(m_btnCancelSlowdown, &QPushButton::clicked, this, &EcrAlarmPage::onCancelSlowdownClicked);
    connect(m_btnCancelShutdown, &QPushButton::clicked, this, &EcrAlarmPage::onCancelShutdownClicked);
    connect(m_btnReturn, &QPushButton::clicked, this, &EcrAlarmPage::onReturnClicked);

    btnLayout->addWidget(m_btnAcknowledge);
    btnLayout->addWidget(m_btnCancelSlowdown);
    btnLayout->addWidget(m_btnCancelShutdown);
    btnLayout->addStretch();
    btnLayout->addWidget(m_btnReturn);

    mainLayout->addLayout(btnLayout);

    // 连接数据模型信号
    connect(m_model, &EngineDataModel::alarmListChanged, this, &EcrAlarmPage::onAlarmListChanged);
}

void EcrAlarmPage::onAlarmListChanged()
{
    updateAlarmTable();

    auto alarms = m_model->activeAlarms();
    int count = alarms.size();

    m_lblAlarmCount->setText(tr("活跃报警: %1").arg(count));

    if (count > 0) {
        AlarmType highest = ALARM_NONE;
        for (const auto &a : alarms) {
            if (a.type > highest) highest = a.type;
        }
        QString statusText;
        QString bgColor;
        switch (highest) {
        case ALARM_SHUT_DOWN:
            statusText = tr("故障停车");
            bgColor = "#f00";
            break;
        case ALARM_SLOW_DOWN:
            statusText = tr("故障降速");
            bgColor = "#ff6600";
            break;
        case ALARM_WARNING:
            statusText = tr("警告");
            bgColor = "#ff0";
            break;
        default:
            statusText = tr("正常");
            bgColor = "#333";
            break;
        }
        m_lblAlarmStatus->setText(tr("状态: %1").arg(statusText));
        m_lblAlarmStatus->setStyleSheet(
            QString("background-color: %1; color: black; border: 1px solid #555;"
                    "padding: 4px 10px; font-size: 11px; font-weight: bold;").arg(bgColor));
        m_lblAlarmCount->setStyleSheet(
            QString("background-color: %1; color: black; border: 1px solid #555;"
                    "padding: 4px 10px; font-size: 11px; font-weight: bold;").arg(bgColor));
    } else {
        m_lblAlarmStatus->setText(tr("状态: 正常"));
        m_lblAlarmStatus->setStyleSheet(
            "background-color: #333; color: #0f0; border: 1px solid #555;"
            "padding: 4px 10px; font-size: 11px; font-weight: bold;");
        m_lblAlarmCount->setStyleSheet(
            "background-color: #333; color: #0f0; border: 1px solid #555;"
            "padding: 4px 10px; font-size: 11px; font-weight: bold;");
    }
}

void EcrAlarmPage::updateAlarmTable()
{
    auto alarms = m_model->allAlarms();
    m_alarmTable->setRowCount(alarms.size());

    for (int row = 0; row < alarms.size(); ++row) {
        const auto &alarm = alarms[row];

        // ID
        QTableWidgetItem *idItem = new QTableWidgetItem(QString::number(alarm.id));
        idItem->setTextAlignment(Qt::AlignCenter);
        m_alarmTable->setItem(row, 0, idItem);

        // 名称
        QTableWidgetItem *nameItem = new QTableWidgetItem(alarm.name);
        m_alarmTable->setItem(row, 1, nameItem);

        // 类型
        QString typeStr;
        switch (alarm.type) {
        case ALARM_WARNING:   typeStr = tr("警告"); break;
        case ALARM_SLOW_DOWN: typeStr = tr("降速"); break;
        case ALARM_SHUT_DOWN: typeStr = tr("停车"); break;
        default:              typeStr = tr("未知"); break;
        }
        QTableWidgetItem *typeItem = new QTableWidgetItem(typeStr);
        typeItem->setTextAlignment(Qt::AlignCenter);
        m_alarmTable->setItem(row, 2, typeItem);

        // 状态
        QString stateStr;
        if (alarm.active && !alarm.acknowledged) {
            stateStr = tr("未确认");
        } else if (alarm.active && alarm.acknowledged) {
            stateStr = tr("已确认");
        } else {
            stateStr = tr("已清除");
        }
        QTableWidgetItem *stateItem = new QTableWidgetItem(stateStr);
        stateItem->setTextAlignment(Qt::AlignCenter);
        m_alarmTable->setItem(row, 3, stateItem);

        // 时间
        QTableWidgetItem *timeItem = new QTableWidgetItem(
            alarm.timestamp.toString("HH:mm:ss"));
        timeItem->setTextAlignment(Qt::AlignCenter);
        m_alarmTable->setItem(row, 4, timeItem);

        // 根据报警类型设置行颜色
        QColor rowColor;
        switch (alarm.type) {
        case ALARM_SHUT_DOWN: rowColor = QColor(180, 0, 0); break;
        case ALARM_SLOW_DOWN: rowColor = QColor(180, 100, 0); break;
        case ALARM_WARNING:   rowColor = QColor(180, 180, 0); break;
        default:              rowColor = QColor(51, 51, 51); break;
        }
        for (int col = 0; col < 5; ++col) {
            if (auto *item = m_alarmTable->item(row, col)) {
                item->setBackground(rowColor);
            }
        }
    }
}

void EcrAlarmPage::onAcknowledgeClicked()
{
    emit acknowledgeAllRequested();
}

void EcrAlarmPage::onCancelSlowdownClicked()
{
    emit cancelSlowdownRequested();
}

void EcrAlarmPage::onCancelShutdownClicked()
{
    emit cancelShutdownRequested();
}

void EcrAlarmPage::onReturnClicked()
{
    emit returnHomeRequested();
}

void EcrAlarmPage::retranslateUi()
{
    m_alarmTable->setHorizontalHeaderLabels({
        tr("ID"), tr("报警名称"), tr("类型"), tr("状态"), tr("时间")
    });
    m_lblAlarmCount->setText(tr("活跃报警: %1").arg(m_model->activeAlarmCount()));
    m_btnAcknowledge->setText(tr("确认报警"));
    m_btnCancelSlowdown->setText(tr("取消降速"));
    m_btnCancelShutdown->setText(tr("取消停车"));
    m_btnReturn->setText(tr("返回"));
}
