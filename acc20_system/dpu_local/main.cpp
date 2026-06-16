#include <QApplication>
#include <QFont>
#include "mainwindow.h"
#include "src/core/local_controller.h"
#include "src/config/local_config.h"

#ifndef ACC20_NO_CAN_HARDWARE
#include "../common/can_interface.h"
#endif

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);

    app.setApplicationName("DpuLocal");
    app.setApplicationVersion("1.0.0");
    app.setOrganizationName("Acc20");

    app.setFont(QFont("Arial", 8));

    LocalController controller;
    if (!controller.initialize("../local_config.ini")) {
        qCritical("Failed to initialize Local controller");
        return -1;
    }

#ifndef ACC20_NO_CAN_HARDWARE
    CanInterface *canIf = new CanInterface(NODE_MEI, &controller);
    bool canOk = canIf->initialize(controller.config()->can0Interface(),
                                   controller.config()->can1Interface(),
                                   controller.config()->canBaudRate());
    if (!canOk) {
        qWarning("[DpuLocal] CAN interface initialization failed");
    } else {
        qDebug("[DpuLocal] CAN interface initialized: %s/%s",
               qPrintable(controller.config()->can0Interface()),
               qPrintable(controller.config()->can1Interface()));
    }

    QObject::connect(canIf, &CanInterface::frameReceived, &controller, &LocalController::handleCanFrame);
    QObject::connect(&controller, &LocalController::sendCanFrame,
                     canIf, static_cast<void (CanInterface::*)(const CanFrame&)>(&CanInterface::sendFrame));
#endif

    MainWindow mainWindow(&controller);
    mainWindow.show();

    return app.exec();
}