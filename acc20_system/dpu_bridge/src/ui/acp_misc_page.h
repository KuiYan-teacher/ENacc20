/*
 * @file acp_misc_page.h
 * @brief 杂项页面
 *
 * ACP 杂项菜单子页面（参数设置、测试、系统信息）
 */
#ifndef ACP_MISC_PAGE_H
#define ACP_MISC_PAGE_H

#include <QWidget>
#include <QLabel>
#include <QPushButton>
#include <QVBoxLayout>
#include <QSlider>

class BridgeController;

/// ACP 杂项菜单子页面（参数设置、I/O测试、调光、系统信息）
class AcpMiscPage : public QWidget {
    Q_OBJECT
public:
    explicit AcpMiscPage(BridgeController *controller = nullptr, QWidget *parent = nullptr);

signals:
    void dimmingChanged(int percent);
    void lampTestRequested();
    void alarmTestRequested();
    void returnHomeRequested();

public slots:
    void retranslateUi();

private:
    BridgeController *m_controller;
    QSlider *m_dimmingSlider;
    QLabel *m_sysInfoLabel;
    QLabel *m_titleLabel;
    QLabel *m_dimLabel;
    QLabel *m_testLabel;
    QLabel *m_infoLabel;
    QLabel *m_hintLabel;
    QPushButton *m_lampBtn;
    QPushButton *m_alarmBtn;
    QPushButton *m_returnButton;
};

#endif // ACP_MISC_PAGE_H
