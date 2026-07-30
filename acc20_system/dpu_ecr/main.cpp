#include <QApplication>
#include <QFont>
#include "mainwindow.h"
#include "src/core/ecr_controller.h"
#include "src/config/ecr_config.h"

#include "../common/can_interface.h"
#include "../common/config_path.h"

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);

    app.setApplicationName("DpuEcr");
    app.setApplicationVersion("1.0.0");
    app.setOrganizationName("Acc20");

    app.setFont(QFont("Arial", 8));

    EcrController controller;
    const QString configPath =
        ConfigPath::resolve(QStringLiteral("ecr_config.ini"), app.arguments());
    if (!controller.initialize(configPath)) {
        qCritical("Failed to initialize ECR controller");
        return -1;
    }

    CanInterface *canIf = new CanInterface(NODE_MPP, &controller);
    bool canOk = canIf->initialize(controller.config()->can0Interface(),
                                   controller.config()->can1Interface(),
                                   controller.config()->canBaudRate());
    controller.setCanInterface(canIf);
    if (!canOk) {
        qWarning("[DpuEcr] CAN interface initialization failed");
    } else {
        qDebug("[DpuEcr] CAN interface initialized: %s/%s",
               qPrintable(controller.config()->can0Interface()),
               qPrintable(controller.config()->can1Interface()));
    }

    QObject::connect(canIf, &CanInterface::frameReceived, &controller, &EcrController::handleCanFrame);

    MainWindow mainWindow(&controller);
    mainWindow.show();

    return app.exec();
}
