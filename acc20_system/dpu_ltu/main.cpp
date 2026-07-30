/*
 * @file main.cpp
 * @brief 车钟DPU程序入口
 *
 * 初始化车钟控制器(LtuController)和CAN通信接口
 * 对标 Kongsberg ACC20 系统LTU(Lever Telegraph Unit)
 *
 * 车钟DPU是无GUI的后台进程，运行于嵌入式ARM平台
 * 负责采集手柄位置信号并周期性发送到CAN总线
 */
#include <QCoreApplication>
#include <QDebug>

#include "can_interface.h"
#include "config_path.h"
#include "src/core/ltu_controller.h"
#include "src/config/ltu_config.h"

int main(int argc, char *argv[])
{
    QCoreApplication app(argc, argv);

    app.setApplicationName("DpuLtu");
    app.setApplicationVersion("1.0.0");
    app.setOrganizationName("Acc20");

    qDebug() << "========================================";
    qDebug() << "  ACC20 LTU - 车钟DPU";
    qDebug() << "  Lever Telegraph Unit";
    qDebug() << "========================================";

    // 1. 加载配置
    const QString configPath =
        ConfigPath::resolve(QStringLiteral("ltu_config.ini"), app.arguments());
    LtuConfig config(configPath);
    if (!config.load()) {
        qWarning() << "[LTU] 配置加载失败, 使用默认值";
    }

    // 2. 创建车钟控制器
    DpuNodeId nodeId = (config.nodeId() == 7) ? NODE_LTU2 : NODE_LTU;
    LtuController controller(nodeId, config);

    CanInterface canIf(nodeId, &controller);
    const bool canOk = canIf.initialize(config.can0Interface(),
                                        config.can1Interface(),
                                        config.canBaudRate());
    controller.setCanInterface(&canIf);
    QObject::connect(&canIf, &CanInterface::frameReceived,
                     &controller, &LtuController::processCanFrame);
    if (!canOk) {
        qWarning() << "[LTU] CAN 接口初始化失败";
    }

    if (!controller.initialize()) {
        qCritical() << "[LTU] 车钟控制器初始化失败";
        return -1;
    }

    qDebug() << "[LTU] 车钟DPU启动完成"
             << "节点:" << dpuNodeName(nodeId)
             << "(ID: 0x" << QString::number(static_cast<int>(nodeId), 16) << ")"
             << "类型:" << config.nodeType();

    return app.exec();
}
