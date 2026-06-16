#ifndef ECR_ALARM_PAGE_H
#define ECR_ALARM_PAGE_H

#include <QWidget>
#include <QTableWidget>
#include <QPushButton>
#include <QLabel>
#include "enums.h"

class EngineDataModel;

/// 集控室报警页面
/// 显示和管理主机报警信息
class EcrAlarmPage : public QWidget {
    Q_OBJECT

public:
    explicit EcrAlarmPage(EngineDataModel *model, QWidget *parent = nullptr);

signals:
    /// 确认所有报警
    void acknowledgeAllRequested();

    /// 取消降速
    void cancelSlowdownRequested();

    /// 取消停车
    void cancelShutdownRequested();

    /// 返回主页
    void returnHomeRequested();

public slots:
    void retranslateUi();

private slots:
    void onAlarmListChanged();
    void onAcknowledgeClicked();
    void onCancelSlowdownClicked();
    void onCancelShutdownClicked();
    void onReturnClicked();

private:
    void setupUi();
    void updateAlarmTable();

    EngineDataModel *m_model;

    QTableWidget *m_alarmTable;
    QLabel *m_lblAlarmCount;
    QLabel *m_lblAlarmStatus;
    QPushButton *m_btnAcknowledge;
    QPushButton *m_btnCancelSlowdown;
    QPushButton *m_btnCancelShutdown;
    QPushButton *m_btnReturn;
};

#endif // ECR_ALARM_PAGE_H
