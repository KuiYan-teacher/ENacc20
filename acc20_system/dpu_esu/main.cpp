/*
 * @Author: 严奎 18151008606@163.com
 * @Date: 2026-06-11 08:30:00
 * @LastEditors: 严奎 18151008606@163.com
 * @LastEditTime: 2026-06-11 13:32:13
 * @FilePath: \acc20\acc20_system\dpu_esu\main.cpp
 * @Description: 这是默认设置,请设置`customMade`, 打开koroFileHeader查看配置 进行设置: https://github.com/OBKoro1/koro1FileHeader/wiki/%E9%85%8D%E7%BD%AE
 */
/*
 * @file main.cpp
 * @brief 主机安全单元DPU程序入口
 *
 * 初始化安全单元控制器(EsuController)
 * 对标 Kongsberg ACC20 系统的 Engine Safety Unit (ESU)
 * 纯后台进程，无GUI界面
 */
#include <QCoreApplication>
#include <QDebug>
#include "src/core/esu_controller.h"
#include "src/config/esu_config.h"
#include "../common/can_interface.h"
#include "../common/config_path.h"

int main(int argc, char *argv[])
{
    QCoreApplication app(argc, argv);

    app.setApplicationName("DpuEsu");
    app.setApplicationVersion("1.0.0");
    app.setOrganizationName("Acc20");

    qDebug() << "========================================";
    qDebug() << "  ACC20 主机安全单元DPU (ESU)";
    qDebug() << "  Kongsberg AC C20 Engine Safety Unit";
    qDebug() << "========================================";

    // 加载配置文件 (从源代码目录读取)
    const QString configPath =
        ConfigPath::resolve(QStringLiteral("esu_config.ini"), app.arguments());
    EsuConfig config(configPath);
    if (!config.load()) {
        qWarning() << "[ESU] 配置加载失败, 使用默认值";
    }

    // 创建安全单元控制器
    EsuController controller;

    // 创建 CAN 接口
    CanInterface canIf(static_cast<DpuNodeId>(config.nodeId()), &controller);

    // 初始化 CAN 接口（从配置文件读取接口名称）
    bool canOk = canIf.initialize(config.can0Interface(),
                                  config.can1Interface(),
                                  config.canBaudRate());
    if (!canOk) {
        qWarning() << "[ESU] CAN 接口初始化失败, 使用桩模式";
    } else {
        qDebug() << "[ESU] CAN 接口初始化成功:"
                 << config.can0Interface() << "/" << config.can1Interface();
    }

    // 注入 CAN 接口到控制器
    controller.setCanInterface(&canIf);

    // 连接 CAN 接收信号
    QObject::connect(&canIf, &CanInterface::frameReceived,
                     &controller, &EsuController::processCanFrame);

    // 初始化控制器
    if (!controller.initialize(configPath)) {
        qCritical("[ESU] 初始化失败, 程序退出");
        return -1;
    }

    qDebug() << "[ESU] 主机安全单元已启动, 节点ID:"
             << static_cast<int>(controller.getNodeId());

    return app.exec();
}
