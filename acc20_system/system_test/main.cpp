/*
 * @file main.cpp
 * @brief 系统集成测试程序入口
 *
 * 运行所有ACC20系统DPU节点的集成测试
 * 包括CAN协议测试、各DPU节点测试、控制权切换测试
 */
#include <QCoreApplication>
#include <QDebug>
#include <QTest>

#include "src/test_runner.h"
#include "tests/test_can_protocol.h"
#include "tests/test_bridge_dpu.h"
#include "tests/test_ecr_dpu.h"
#include "tests/test_mei_dpu.h"
#include "tests/test_dgu_dpu.h"
#include "tests/test_esu_dpu.h"
#include "tests/test_control_transfer.h"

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

    // 执行编译进工程的 QtTest 类，避免测试源文件存在但未被运行。
    TestCanProtocol protocolTests;
    TestBridgeDpu bridgeTests;
    TestEcrDpu ecrTests;
    TestMeiDpu meiTests;
    TestDguDpu dguTests;
    TestEsuDpu esuTests;
    TestControlTransfer transferTests;
    failed += QTest::qExec(&protocolTests, argc, argv);
    failed += QTest::qExec(&bridgeTests, argc, argv);
    failed += QTest::qExec(&ecrTests, argc, argv);
    failed += QTest::qExec(&meiTests, argc, argv);
    failed += QTest::qExec(&dguTests, argc, argv);
    failed += QTest::qExec(&esuTests, argc, argv);
    failed += QTest::qExec(&transferTests, argc, argv);

    qDebug() << "========================================";
    if (failed == 0) {
        qDebug() << "  所有测试通过!";
    } else {
        qDebug() << "  有" << failed << "个测试失败!";
    }
    qDebug() << "========================================";

    return failed;
}
