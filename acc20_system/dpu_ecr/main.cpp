#include <QApplication>
#include <QFont>
#include "mainwindow.h"
#include "src/core/ecr_controller.h"
#include "src/config/ecr_config.h"

#ifndef ACC20_NO_CAN_HARDWARE
#include "../common/can_interface.h"
#endif

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);

    app.setApplicationName("DpuEcr");
    app.setApplicationVersion("1.0.0");
    app.setOrganizationName("Acc20");

    app.setFont(QFont("Arial", 8));

    EcrController controller;
    if (!controller.initialize("../ecr_config.ini")) {
        qCritical("Failed to initialize ECR controller");
        return -1;
    }

#ifndef ACC20_NO_CAN_HARDWARE
    CanInterface *canIf = new CanInterface(NODE_MPP, &controller);
    bool canOk = canIf->initialize(controller.config()->can0Interface(),
                                   controller.config()->can1Interface(),
                                   controller.config()->canBaudRate());
    if (!canOk) {
        qWarning("[DpuEcr] CAN interface initialization failed");
    } else {
        qDebug("[DpuEcr] CAN interface initialized: %s/%s",
               qPrintable(controller.config()->can0Interface()),
               qPrintable(controller.config()->can1Interface()));
    }

    QObject::connect(canIf, &CanInterface::frameReceived, &controller, &EcrController::handleCanFrame);
    QObject::connect(&controller, &EcrController::sendCanFrame,
                     canIf, static_cast<void (CanInterface::*)(const CanFrame&)>(&CanInterface::sendFrame));
#endif

    MainWindow mainWindow(&controller);
    mainWindow.show();

    return app.exec();
}