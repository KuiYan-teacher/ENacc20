/*
 * @file acp_control_page.h
 * @brief 控制页面
 *
 * ACP 控制位置/模式子页面
 */
#ifndef ACP_CONTROL_PAGE_H
#define ACP_CONTROL_PAGE_H

#include <QWidget>
#include <QLabel>
#include <QPushButton>
#include <QVBoxLayout>
#include "engine_data.h"

class EngineDataModel;

/// ACP 控制位置/模式子页面
class AcpControlPage : public QWidget {
    Q_OBJECT
public:
    explicit AcpControlPage(EngineDataModel *model, QWidget *parent = nullptr);

signals:
    void requestControlChange(ControlPosition pos);
    void returnHomeRequested();

public slots:
    void refresh();
    void retranslateUi();

private:
    EngineDataModel *m_model;
    QLabel *m_lblCurrentPos;
    QLabel *m_lblGear;
    QLabel *m_lblAuxState;
    QLabel *m_lblSetpoint;
    QPushButton *m_btnBridge;
    QPushButton *m_btnEcr;
    QPushButton *m_btnLocal;
    QLabel *m_titleLabel;
    QLabel *m_sepLabel;
    QLabel *m_hintLabel;
    QPushButton *m_returnButton;
    QLabel *m_currentLabel;
    QLabel *m_gearLabel;
    QLabel *m_auxLabel;
    QLabel *m_setpointLabel;
};

#endif // ACP_CONTROL_PAGE_H
