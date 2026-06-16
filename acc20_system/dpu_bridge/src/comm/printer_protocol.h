/*
 * @file printer_protocol.h
 * @brief 打印机协议
 *
 * 车令打印机 Modbus 协议模块
 * 驾驶台 BMU 通过 RS485/Modbus RTU 连接车令打印机（从站地址 0x02）
 * 实时记录所有车令操作
 */
#ifndef PRINTER_PROTOCOL_H
#define PRINTER_PROTOCOL_H

#include <QObject>
#include <QDateTime>
#include <QString>
#include <QList>
#include "engine_data.h"

/// 车令打印机 Modbus 协议模块
/// 驾驶台 BMU 通过 RS485/Modbus RTU 连接车令打印机（从站地址 0x02）
/// 实时记录所有车令操作
class PrinterProtocol : public QObject {
    Q_OBJECT

public:
    explicit PrinterProtocol(QObject *parent = nullptr);

    // ===================== 车令事件类型 =====================
    enum EventType {
        EVENT_GEAR_CHANGE,          ///< 手柄挡位变化
        EVENT_CONTROL_TRANSFER,     ///< 控制权切换
        EVENT_AUX_TELEGRAPH,        ///< 副车钟变化
        EVENT_EMERGENCY_STOP,       ///< 应急停车
        EVENT_EMERGENCY_RESET,      ///< 应急停车复位
        EVENT_ALARM_SHD,            ///< SHUT DOWN 报警
        EVENT_ALARM_SLD,            ///< SLOW DOWN 报警
        EVENT_ALARM_CLEAR           ///< 报警清除
    };

    /// 单条车令记录
    struct TelegraphRecord {
        QDateTime timestamp;
        EventType eventType;
        QString description;
        QString detail;
    };

    // ===================== 事件记录 =====================
    void logGearChange(TelegraphGear from, TelegraphGear to);
    void logControlTransfer(ControlPosition from, ControlPosition to);
    void logAuxTelegraph(AuxTelegraphState state);
    void logEmergencyStop(bool active);
    void logAlarm(AlarmType type, const QString &name, bool active);

    // ===================== 记录查询 =====================
    QList<TelegraphRecord> recentRecords(int count = 20) const;
    int totalRecords() const;
    void clearRecords();

    // ===================== Modbus 寄存器映射 =====================
    QByteArray buildPrintCommand(const TelegraphRecord &record) const;
    static QByteArray buildStatusQuery();

    // ===================== Modbus 寄存器定义 =====================
    enum PrinterRegisters {
        REG_PRINTER_STATUS    = 0x0000,
        REG_PRINT_COMMAND     = 0x0001,
        REG_EVENT_TYPE        = 0x0002,
        REG_TIMESTAMP_H       = 0x0003,
        REG_TIMESTAMP_L       = 0x0004,
        REG_TEXT_LENGTH       = 0x0005,
        REG_TEXT_BLOCK        = 0x0010,
        PRINTER_SLAVE_ADDR    = 0x02,
    };

signals:
    void recordAdded(const TelegraphRecord &record);
    void printerError(const QString &error);

private:
    QList<TelegraphRecord> m_records;
};

#endif // PRINTER_PROTOCOL_H
