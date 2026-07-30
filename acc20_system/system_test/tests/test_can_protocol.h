/*
 * @file test_can_protocol.h
 * @brief CAN协议测试
 *
 * 测试CAN协议的编解码、消息结构体、工具函数等
 */
#ifndef TEST_CAN_PROTOCOL_H
#define TEST_CAN_PROTOCOL_H

#include <QObject>

/// CAN协议测试类
class TestCanProtocol : public QObject {
    Q_OBJECT

private slots:
    /// CAN ID编码/解码测试
    void testCanIdEncoding();

    /// CAN帧数据负载打包/解包测试
    void testCanFramePayload();

    /// CAN消息结构体大小和对齐测试
    void testCanMessageStructures();

    /// 挡位转换函数测试
    void testGearConversion();

    /// 工具函数测试
    void testUtilityFunctions();

    /// 统一控制权与命令来源校验测试
    void testControlAuthority();

    /// 双 CAN 载荷去重与节点心跳在线测试
    void testCanRedundancyDedup();
};

#endif // TEST_CAN_PROTOCOL_H
