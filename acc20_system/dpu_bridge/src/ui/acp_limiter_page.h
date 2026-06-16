/*
 * @file acp_limiter_page.h
 * @brief 限制器页面
 *
 * ACP 限制器/主机状态子页面
 */
#ifndef ACP_LIMITER_PAGE_H
#define ACP_LIMITER_PAGE_H

#include <QWidget>
#include <QLabel>
#include <QVBoxLayout>
#include <QGridLayout>
#include <QPushButton>

class EngineDataModel;

/// ACP 限制器/主机状态子页面
class AcpLimiterPage : public QWidget {
    Q_OBJECT
public:
    explicit AcpLimiterPage(EngineDataModel *model, QWidget *parent = nullptr);

public slots:
    void refresh();
    void retranslateUi();

signals:
    void returnHomeRequested();

private:
    EngineDataModel *m_model;
    QLabel *m_lblMinRpm;
    QLabel *m_lblMaxRpm;
    QLabel *m_lblCriticalLow;
    QLabel *m_lblCriticalHigh;
    QLabel *m_lblEngineState;
    QLabel *m_lblStartBlock;
    QLabel *m_titleLabel;
    QLabel *m_section1Label;
    QLabel *m_section2Label;
    QLabel *m_hintLabel;
    QPushButton *m_returnButton;
    QLabel *m_minRpmLabel;
    QLabel *m_maxRpmLabel;
    QLabel *m_criticalLowLabel;
    QLabel *m_criticalHighLabel;
};

#endif // ACP_LIMITER_PAGE_H
