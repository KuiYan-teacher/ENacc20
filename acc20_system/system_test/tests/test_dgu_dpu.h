/*
 * @file test_dgu_dpu.h
 * @brief 调速器DPU测试
 *
 * 测试DGU节点的初始化、PID控制、燃油数据发送等功能
 */
#ifndef TEST_DGU_DPU_H
#define TEST_DGU_DPU_H

#include <QObject>

/// 调速器DPU测试类
class TestDguDpu : public QObject {
    Q_OBJECT

private slots:
    /// 调速器DPU初始化测试
    void testDguInitialization();

    /// PID控制测试
    void testDguPidControl();

    /// 燃油数据发送测试
    void testDguFuelData();
};

#endif // TEST_DGU_DPU_H
