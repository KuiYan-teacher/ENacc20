/*
 * @file main.cpp
 * @brief 转速检测DPU程序入口
 *
 * 初始化转速检测控制器(RpmuController)
 * 对标 Kongsberg ACC20 系统的 RPM Detector Unit (RPMU)
 * 纯后台进程，无GUI界面
 */
#include <QCoreApplication>
#include <QDebug>
#include "src/core/rpmu_controller.h"
#include "src/config/rpmu_config.h"
#include "../common/can_interface.h"
#include "../common/config_path.h"

int main(int argc, char *argv[])
{
    QCoreApplication app(argc, argv);

    app.setApplicationName("DpuRpmu");
    app.setApplicationVersion("1.0.0");
    app.setOrganizationName("Acc20");

    // 创建转速检测控制器
    RpmuController controller;
    const QString configPath =
        ConfigPath::resolve(QStringLiteral("rpmu_config.ini"), app.arguments());
    if (!controller.initialize(configPath)) {
        qCritical("[RPMU] 初始化失败, 程序退出");
        return -1;
    }

    CanInterface canIf(controller.getNodeId(), &controller);
    const bool canOk = canIf.initialize(controller.config()->can0Interface(),
                                        controller.config()->can1Interface(),
                                        controller.config()->canBaudRate());
    controller.setCanInterface(&canIf);
    QObject::connect(&canIf, &CanInterface::frameReceived,
                     &controller, &RpmuController::processCanFrame);
    if (!canOk) {
        qWarning("[RPMU] CAN 接口初始化失败");
    }

    qDebug() << "[RPMU] 转速检测单元已启动, 节点ID:"
             << static_cast<int>(controller.getNodeId());

    return app.exec();
}
