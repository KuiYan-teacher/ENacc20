/*
 * @file main.cpp
 * @brief 系统集成测试程序入口
 *
 * 运行所有ACC20系统DPU节点的集成测试
 * 包括CAN协议测试、各DPU节点测试、控制权切换测试
 */
#include <QCoreApplication>
#include <QDebug>

#include "src/test_runner.h"

int main(int argc, char *argv[])
{
    QCoreApplication app(argc, argv);

    app.setApplicationName("SystemTest");
    app.setApplicationVersion("1.0.0");
    app.setOrganizationName("Acc20");

    qDebug() << "========================================";
    qDebug() << "  ACC20 系统集成测试";
    qDebug() << "  System Integration Test";
    qDebug() << "========================================";

    // 创建测试运行器
    TestRunner runner;
    runner.loadConfig("test_config.ini");

    // 执行所有测试
    int failed = runner.runAll();

    qDebug() << "========================================";
    if (failed == 0) {
        qDebug() << "  所有测试通过!";
    } else {
        qDebug() << "  有" << failed << "个测试失败!";
    }
    qDebug() << "========================================";

    return failed;
}
