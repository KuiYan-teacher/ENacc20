/*
 * @file acp_alarm_page.cpp
 * @brief 报警页面实现
 *
 * 显示活动报警列表，支持刷新和翻译
 */
#include "acp_alarm_page.h"
#include "engine_data.h"
#include <QPushButton>

AcpAlarmPage::AcpAlarmPage(EngineDataModel *model, QWidget *parent)
    : QWidget(parent)
    , m_model(model)
{
    setStyleSheet("background-color: #4b5861; color: white;");

    QVBoxLayout *layout = new QVBoxLayout(this);
    layout->setSpacing(8);

    m_titleLabel = new QLabel(tr("Alarms / Safety System"), this);
    m_titleLabel->setFont(QFont("Arial", 14, QFont::Bold));
    m_titleLabel->setStyleSheet("color: white; padding: 8px;");
    layout->addWidget(m_titleLabel);

    m_statusLabel = new QLabel(tr("No active alarms"), this);
    m_statusLabel->setStyleSheet("color: #0f0; padding: 4px; font-size: 12px;");
    layout->addWidget(m_statusLabel);

    m_alarmList = new QListWidget(this);
    m_alarmList->setStyleSheet(
        "QListWidget { background-color: #333; color: white; border: 1px solid #555; }"
        "QListWidget::item { padding: 6px; }"
        "QListWidget::item:selected { background-color: #555; }");
    m_alarmList->setFont(QFont("Arial", 10));
    layout->addWidget(m_alarmList, 1);

    // 返回按钮
    m_returnButton = new QPushButton(tr("Return Home"), this);
    m_returnButton->setStyleSheet(
        "QPushButton { background-color: #333; color: white; border: 2px solid #555; border-radius: 6px; padding: 6px; font-weight: bold; }"
        "QPushButton:hover { background-color: #555; }");
    connect(m_returnButton, &QPushButton::clicked, this, &AcpAlarmPage::returnHomeRequested);
    layout->addWidget(m_returnButton);

    // 底部返回提示
    m_hintLabel = new QLabel(tr("Press HOME to return"), this);
    m_hintLabel->setStyleSheet("color: #888; font-size: 9px; padding: 4px;");
    m_hintLabel->setAlignment(Qt::AlignCenter);
    layout->addWidget(m_hintLabel);

    connect(m_model, &EngineDataModel::alarmListChanged, this, &AcpAlarmPage::refreshAlarmList);
}

void AcpAlarmPage::refreshAlarmList()
{
    m_alarmList->clear();
    auto alarms = m_model->allAlarms();

    if (alarms.isEmpty()) {
        m_statusLabel->setText(tr("No alarms"));
        m_statusLabel->setStyleSheet("color: #0f0; padding: 4px; font-size: 12px;");
        return;
    }

    int activeCount = 0;
    for (const auto &a : alarms) {
        if (a.active) activeCount++;
    }

    m_statusLabel->setText(tr("Active alarms: %1 / Total: %2").arg(activeCount).arg(alarms.size()));
    m_statusLabel->setStyleSheet(
        activeCount > 0 ? "color: #ff0; padding: 4px; font-size: 12px;"
                        : "color: #0f0; padding: 4px; font-size: 12px;");

    for (const auto &a : alarms) {
        QString typeStr;
        QColor typeColor;
        switch (a.type) {
        case ALARM_SHUT_DOWN: typeStr = "[SHD]"; typeColor = QColor("#ff0000"); break;
        case ALARM_SLOW_DOWN: typeStr = "[SLD]"; typeColor = QColor("#ff9800"); break;
        default: typeStr = "[WARN]"; typeColor = QColor("#ffcc00"); break;
        }

        QString entry = QString("%1 %2  %3  %4")
            .arg(a.active ? "●" : "○")
            .arg(typeStr)
            .arg(a.name)
            .arg(a.acknowledged ? tr("[ACK]") : tr("[NEW]"));
        QListWidgetItem *item = new QListWidgetItem(entry);
        item->setForeground(a.active ? typeColor : QColor("#666"));
        if (!a.active) item->setForeground(QColor("#555"));
        m_alarmList->addItem(item);
    }
}

void AcpAlarmPage::retranslateUi()
{
    m_titleLabel->setText(tr("Alarms / Safety System"));
    m_returnButton->setText(tr("Return Home"));
    m_hintLabel->setText(tr("Press HOME to return"));
    refreshAlarmList();
}
