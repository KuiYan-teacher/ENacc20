/*
 * @Author: 严奎 18151008606@163.com
 * @Date: 2026-06-11 08:30:00
 * @LastEditors: 严奎 18151008606@163.com
 * @LastEditTime: 2026-06-11 13:30:36
 * @FilePath: \acc20\acc20_system\dpu_dgu\main.cpp
 * @Description: 这是默认设置,请设置`customMade`, 打开koroFileHeader查看配置 进行设置: https://github.com/OBKoro1/koro1FileHeader/wiki/%E9%85%8D%E7%BD%AE
 */
#include <QCoreApplication>
#include <QDebug>

#include "can_interface.h"
#include "canbus_stub.h"
#include "src/core/dgu_controller.h"
#include "src/config/dgu_config.h"
#include "config_path.h"

// ============================================================
// ACC20 数字调速器DPU (DGU) 主入口
// 仿照 Kongsberg ACC20 系统的机舱 DPU 节点
// 纯后台进程, 无 GUI
// ============================================================

int main(int argc, char *argv[])
{
    QCoreApplication app(argc, argv);
    app.setApplicationName("DpuDgu");
    app.setApplicationVersion("1.0.0");

    qDebug() << "========================================";
    qDebug() << "  ACC20 数字调速器DPU (DGU)";
    qDebug() << "  Kongsberg AC C20 Distributed Engine Remote Control";
    qDebug() << "========================================";

    // 创建 DGU 控制器
    DguController controller;
    const QString configPath =
        ConfigPath::resolve(QStringLiteral("dgu_config.ini"), app.arguments());
    if (!controller.initialize(configPath)) {
        qCritical() << "[DGU] 控制器初始化失败, 程序退出";
        return -1;
    }

    // 创建 CAN 接口
    CanInterface canIf(NODE_DGU, &controller);

    // 初始化 CAN 接口（从配置文件读取接口名称）
    bool canOk = canIf.initialize(controller.config()->can0Interface(),
                                  controller.config()->can1Interface(),
                                  controller.config()->canBaudRate());
    if (!canOk) {
        qWarning() << "[DGU] CAN 接口初始化失败, 使用桩模式";
    } else {
        qDebug() << "[DGU] CAN 接口初始化成功:"
                 << controller.config()->can0Interface() << "/"
                 << controller.config()->can1Interface();
    }

    // 注入 CAN 接口到控制器
    controller.setCanInterface(&canIf);

    // 连接 CAN 接收信号
    QObject::connect(&canIf, &CanInterface::frameReceived,
                     &controller, &DguController::processCanFrame);

    qDebug() << "[DGU] 系统启动完成, 节点ID: 0x"
             << QString::number(static_cast<int>(NODE_DGU), 16)
             << ", 进入事件循环...";

    return app.exec();
}
