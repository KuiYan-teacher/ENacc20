#include "test_control_transfer.h"
#include "../src/can_bus_simulator.h"
#include "../src/dpu_node_simulator.h"

#include <QTest>

namespace {

CanFrame transferFrame(DpuNodeId source, ControlPosition from,
                       ControlPosition to, TransferRequestType type,
                       uint16_t transactionId = 1,
                       uint16_t stateVersion = 1)
{
    CanMsgTransferReq message{};
    message.fromPosition = static_cast<uint8_t>(from);
    message.toPosition = static_cast<uint8_t>(to);
    message.requestType = static_cast<uint8_t>(type);
    message.transactionId = transactionId;
    message.stateVersion = stateVersion;
    message.flags = type == TRANSFER_FORCE ? 1 : 0;

    CanFrame frame;
    frame.from(message);
    frame.id = CanFrame::makeCanId(CAN_FUNC_TRANSFER_REQ, source,
                                    NODE_BROADCAST);
    return frame;
}

void registerNode(CanBusSimulator &bus, DpuNodeSimulator &node,
                  DpuNodeId id)
{
    node.setCanBus(&bus);
    bus.registerNode(id, &node);
    QVERIFY(node.initialize());
}

} // namespace

void TestControlTransfer::testBridgeToEcr()
{
    CanBusSimulator bus;
    DpuNodeSimulator acp(NODE_ACP);
    DpuNodeSimulator ecr(NODE_MPP);
    registerNode(bus, acp, NODE_ACP);
    registerNode(bus, ecr, NODE_MPP);

    acp.sendFrame(transferFrame(NODE_ACP, CONTROL_BRIDGE, CONTROL_ECR,
                                TRANSFER_REQUEST));
    ecr.sendFrame(transferFrame(NODE_MPP, CONTROL_BRIDGE, CONTROL_ECR,
                                TRANSFER_ACCEPT));

    QVERIFY(acp.receivedFrameCount(CAN_FUNC_TRANSFER_REQ) >= 1);
    const CanMsgTransferReq confirmation =
        acp.receivedFrames().last().as<CanMsgTransferReq>();
    QCOMPARE(confirmation.toPosition, static_cast<uint8_t>(CONTROL_ECR));
    QCOMPARE(confirmation.requestType,
             static_cast<uint8_t>(TRANSFER_ACCEPT));
}

void TestControlTransfer::testEcrToLocal()
{
    CanBusSimulator bus;
    DpuNodeSimulator ecr(NODE_MPP);
    DpuNodeSimulator lcp(NODE_LCP);
    registerNode(bus, ecr, NODE_MPP);
    registerNode(bus, lcp, NODE_LCP);

    ecr.sendFrame(transferFrame(NODE_MPP, CONTROL_ECR, CONTROL_LOCAL,
                                TRANSFER_REQUEST));
    lcp.sendFrame(transferFrame(NODE_LCP, CONTROL_ECR, CONTROL_LOCAL,
                                TRANSFER_ACCEPT));

    QVERIFY(ecr.receivedFrameCount(CAN_FUNC_TRANSFER_REQ) >= 1);
    QCOMPARE(ecr.receivedFrames().last().sourceNode(), NODE_LCP);
}

void TestControlTransfer::testLocalOverride()
{
    CanBusSimulator bus;
    DpuNodeSimulator acp(NODE_ACP);
    DpuNodeSimulator ecr(NODE_MPP);
    DpuNodeSimulator lcp(NODE_LCP);
    registerNode(bus, acp, NODE_ACP);
    registerNode(bus, ecr, NODE_MPP);
    registerNode(bus, lcp, NODE_LCP);

    lcp.sendFrame(transferFrame(NODE_LCP, CONTROL_BRIDGE, CONTROL_LOCAL,
                                TRANSFER_FORCE));

    QVERIFY(acp.receivedFrameCount(CAN_FUNC_TRANSFER_REQ) >= 1);
    QVERIFY(ecr.receivedFrameCount(CAN_FUNC_TRANSFER_REQ) >= 1);
    QCOMPARE(acp.receivedFrames().last().sourceNode(), NODE_LCP);
    QCOMPARE(acp.receivedFrames().last().as<CanMsgTransferReq>().requestType,
             static_cast<uint8_t>(TRANSFER_FORCE));
}

void TestControlTransfer::testTransferReject()
{
    CanBusSimulator bus;
    DpuNodeSimulator acp(NODE_ACP);
    DpuNodeSimulator ecr(NODE_MPP);
    registerNode(bus, acp, NODE_ACP);
    registerNode(bus, ecr, NODE_MPP);

    acp.sendFrame(transferFrame(NODE_ACP, CONTROL_BRIDGE, CONTROL_ECR,
                                TRANSFER_REQUEST));
    ecr.sendFrame(transferFrame(NODE_MPP, CONTROL_BRIDGE, CONTROL_ECR,
                                TRANSFER_REJECT));

    QCOMPARE(acp.receivedFrames().last().as<CanMsgTransferReq>().requestType,
             static_cast<uint8_t>(TRANSFER_REJECT));
}

void TestControlTransfer::testFullTransferCycle()
{
    CanBusSimulator bus;
    DpuNodeSimulator acp(NODE_ACP);
    DpuNodeSimulator ecr(NODE_MPP);
    DpuNodeSimulator lcp(NODE_LCP);
    registerNode(bus, acp, NODE_ACP);
    registerNode(bus, ecr, NODE_MPP);
    registerNode(bus, lcp, NODE_LCP);

    acp.sendFrame(transferFrame(NODE_ACP, CONTROL_BRIDGE, CONTROL_ECR,
                                TRANSFER_REQUEST, 1, 1));
    ecr.sendFrame(transferFrame(NODE_MPP, CONTROL_BRIDGE, CONTROL_ECR,
                                TRANSFER_ACCEPT, 1, 1));
    lcp.sendFrame(transferFrame(NODE_LCP, CONTROL_ECR, CONTROL_LOCAL,
                                TRANSFER_FORCE, 2, 2));
    lcp.sendFrame(transferFrame(NODE_LCP, CONTROL_LOCAL, CONTROL_BRIDGE,
                                TRANSFER_COMMIT, 3, 3));

    QVERIFY(acp.receivedFrameCount(CAN_FUNC_TRANSFER_REQ) >= 3);
    QVERIFY(ecr.receivedFrameCount(CAN_FUNC_TRANSFER_REQ) >= 3);
    QVERIFY(lcp.receivedFrameCount(CAN_FUNC_TRANSFER_REQ) >= 2);
}
