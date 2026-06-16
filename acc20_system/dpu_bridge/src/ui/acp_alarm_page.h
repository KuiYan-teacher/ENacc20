/*
 * @file acp_alarm_page.h
 * @brief 报警页面
 *
 * ACP 报警/安全系统子页面
 */
#ifndef ACP_ALARM_PAGE_H
#define ACP_ALARM_PAGE_H

#include <QWidget>
#include <QLabel>
#include <QListWidget>
#include <QVBoxLayout>
#include <QPushButton>

class EngineDataModel;

/// ACP 报警/安全系统子页面
class AcpAlarmPage : public QWidget {
    Q_OBJECT
public:
    explicit AcpAlarmPage(EngineDataModel *model, QWidget *parent = nullptr);

public slots:
    void refreshAlarmList();
    void retranslateUi();

signals:
    void returnHomeRequested();

private:
    EngineDataModel *m_model;
    QListWidget *m_alarmList;
    QLabel *m_statusLabel;
    QLabel *m_titleLabel;
    QLabel *m_hintLabel;
    QPushButton *m_returnButton;
};

#endif // ACP_ALARM_PAGE_H
