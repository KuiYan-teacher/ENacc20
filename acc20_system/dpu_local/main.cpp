#include <QApplication>
#include <QFont>
#include "mainwindow.h"
#include "src/core/local_controller.h"
#include "src/config/local_config.h"

#include "../common/can_interface.h"
#include "../common/config_path.h"

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);

    app.setApplicationName("DpuLocal");
    app.setApplicationVersion("1.0.0");
    app.setOrganizationName("Acc20");

    app.setFont(QFont("Arial", 8));

    LocalController controller;
    const QString configPath =
        ConfigPath::resolve(QStringLiteral("local_config.ini"), app.arguments());
    if (!controller.initialize(configPath)) {
        qCritical("Failed to initialize Local controller");
        return -1;
    }

    CanInterface *canIf = new CanInterface(NODE_LCP, &controller);
    bool canOk = canIf->initialize(controller.config()->can0Interface(),
                                   controller.config()->can1Interface(),
                                   controller.config()->canBaudRate());
    controller.setCanInterface(canIf);
    if (!canOk) {
        qWarning("[DpuLocal] CAN interface initialization failed");
    } else {
        qDebug("[DpuLocal] CAN interface initialized: %s/%s",
               qPrintable(controller.config()->can0Interface()),
               qPrintable(controller.config()->can1Interface()));
    }

    QObject::connect(canIf, &CanInterface::frameReceived, &controller, &LocalController::handleCanFrame);
    if (controller.localSwitchPosition() == LOCAL_SWITCH_LOCAL) {
        controller.forceTakeControl();
    }

    MainWindow mainWindow(&controller);
    mainWindow.show();

    return app.exec();
}
