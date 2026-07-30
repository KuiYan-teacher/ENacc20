/*
 * @file test_ecr_dpu.h
 * @brief 集控室DPU测试
 *
 * 测试集控室 MPP 节点的初始化、操作、控制权响应等功能
 */
#ifndef TEST_ECR_DPU_H
#define TEST_ECR_DPU_H

#include <QObject>

/// 集控室DPU测试类
class TestEcrDpu : public QObject {
    Q_OBJECT

private slots:
    /// 集控室DPU初始化测试
    void testEcrInitialization();

    /// 集控室操作测试
    void testEcrOperation();

    /// 集控室控制权响应测试
    void testEcrControlResponse();
};

#endif // TEST_ECR_DPU_H
