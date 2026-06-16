#ifndef ACC20_CANBUS_STUB_H
#define ACC20_CANBUS_STUB_H

// ============================================================
// ACC20 CAN 硬件桩 (Windows 开发用)
// 当定义 ACC20_NO_CAN_HARDWARE 宏时, 替代 Qt SerialBus 模块
// 提供与 QCanBusDevice/QCanBusFrame 兼容的桩类型
// ============================================================

#ifdef ACC20_NO_CAN_HARDWARE

#include <QObject>
#include <QByteArray>
#include <QMap>
#include <QTimer>
#include <QDebug>

/// 桩 CAN 帧结构 — 替代 QCanBusFrame
class StubCanBusFrame {
public:
    StubCanBusFrame() : m_id(0), m_extended(true) {}

    quint32 frameId() const { return m_id; }
    void setFrameId(quint32 id) { m_id = id; }

    QByteArray payload() const { return m_data; }
    void setPayload(const QByteArray &data) { m_data = data; }

    bool hasExtendedFrameFormat() const { return m_extended; }
    void setExtendedFrameFormat(bool ext) { m_extended = ext; }

private:
    quint32 m_id;
    QByteArray m_data;
    bool m_extended;
};

/// 桩 CAN 设备 — 替代 QCanBusDevice
/// 在 Windows 开发环境下模拟 CAN 通道收发
class StubCanBusDevice : public QObject {
    Q_OBJECT

public:
    explicit StubCanBusDevice(QObject *parent = nullptr)
        : QObject(parent), m_connected(false)
    {}

    /// 模拟连接
    bool connectDevice() {
        m_connected = true;
        qDebug() << "[StubCAN] Device connected (simulated)";
        return true;
    }

    /// 模拟断开
    void disconnectDevice() {
        m_connected = false;
        qDebug() << "[StubCAN] Device disconnected";
    }

    /// 模拟写入帧 (触发信号)
    bool writeFrame(const StubCanBusFrame &frame) {
        if (!m_connected) return false;
        qDebug() << "[StubCAN] TX:" << QString("ID=0x%1 DLC=%2")
                    .arg(frame.frameId(), 8, 16, QChar('0'))
                    .arg(frame.payload().size());
        emit frameWritten(frame);
        return true;
    }

    /// 模拟注入接收帧 (供测试使用)
    void injectFrame(const StubCanBusFrame &frame) {
        m_recvQueue.append(frame);
        emit framesReceived();
    }

    /// 模拟帧可用数
    int framesAvailable() const { return m_recvQueue.size(); }

    /// 读取一帧
    StubCanBusFrame readFrame() {
        if (m_recvQueue.isEmpty())
            return StubCanBusFrame();
        return m_recvQueue.takeFirst();
    }

    bool isConnected() const { return m_connected; }

    QString errorString() const { return m_errorMsg; }

signals:
    void framesReceived();
    void frameWritten(const StubCanBusFrame &frame);
    void errorOccurred(int error);

private:
    bool m_connected;
    QString m_errorMsg;
    QList<StubCanBusFrame> m_recvQueue;
};

/// 类型别名, 使桩模式下代码无需修改
using QCanBusFrame = StubCanBusFrame;
using QCanBusDevice = StubCanBusDevice;

#endif // ACC20_NO_CAN_HARDWARE

#endif // ACC20_CANBUS_STUB_H
