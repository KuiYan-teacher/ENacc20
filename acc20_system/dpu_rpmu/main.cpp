/*
 * @file main.cpp
 * @brief 转速检测DPU程序入口
 *
 * 初始化转速检测控制器(RpmuController)
 * 对标 Kongsberg ACC20 系统的 RPM Detector Unit (RPMU)
 * 纯后台进程，无GUI界面
 */
#include <QCoreApplication>
#include "src/core/rpmu_controller.h"

int main(int argc, char *argv[])
{
    QCoreApplication app(argc, argv);

    app.setApplicationName("DpuRpmu");
    app.setApplicationVersion("1.0.0");
    app.setOrganizationName("Acc20");

    // 创建转速检测控制器
    RpmuController controller;
    if (!controller.initialize("rpmu_config.ini")) {
        qCritical("[RPMU] 初始化失败, 程序退出");
        return -1;
    }

    qDebug() << "[RPMU] 转速检测单元已启动, 节点ID:"
             << static_cast<int>(controller.getNodeId());

    return app.exec();
}
