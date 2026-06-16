/*
 * @file printer_protocol.cpp
 * @brief 打印机协议实现
 *
 * 车令记录和Modbus命令构建
 */
#include "printer_protocol.h"

PrinterProtocol::PrinterProtocol(QObject *parent)
    : QObject(parent)
{
}

void PrinterProtocol::logGearChange(TelegraphGear from, TelegraphGear to)
{
    TelegraphRecord rec;
    rec.timestamp = QDateTime::currentDateTime();
    rec.eventType = EVENT_GEAR_CHANGE;
    rec.description = QString("Gear: %1 -> %2").arg(gearNameShort(from), gearNameShort(to));
    rec.detail = QString("(%1 rpm -> %2 rpm)").arg(gearNominalRpm(from)).arg(gearNominalRpm(to));
    m_records.append(rec);
    emit recordAdded(rec);
}

void PrinterProtocol::logControlTransfer(ControlPosition from, ControlPosition to)
{
    const char *names[] = {"Local", "ECR", "Bridge"};
    TelegraphRecord rec;
    rec.timestamp = QDateTime::currentDateTime();
    rec.eventType = EVENT_CONTROL_TRANSFER;
    rec.description = QString("Control: %1 -> %2").arg(names[from], names[to]);
    rec.detail = "";
    m_records.append(rec);
    emit recordAdded(rec);
}

void PrinterProtocol::logAuxTelegraph(AuxTelegraphState state)
{
    const char *names[] = {"FWE", "Stand By", "At Sea"};
    TelegraphRecord rec;
    rec.timestamp = QDateTime::currentDateTime();
    rec.eventType = EVENT_AUX_TELEGRAPH;
    rec.description = QString("Aux Telegraph: %1").arg(names[static_cast<int>(state)]);
    rec.detail = "";
    m_records.append(rec);
    emit recordAdded(rec);
}

void PrinterProtocol::logEmergencyStop(bool active)
{
    TelegraphRecord rec;
    rec.timestamp = QDateTime::currentDateTime();
    rec.eventType = active ? EVENT_EMERGENCY_STOP : EVENT_EMERGENCY_RESET;
    rec.description = active ? "EMERGENCY STOP ACTIVATED" : "Emergency Stop Reset";
    rec.detail = "";
    m_records.append(rec);
    emit recordAdded(rec);
}

void PrinterProtocol::logAlarm(AlarmType type, const QString &name, bool active)
{
    TelegraphRecord rec;
    rec.timestamp = QDateTime::currentDateTime();
    rec.eventType = active ? (type == ALARM_SHUT_DOWN ? EVENT_ALARM_SHD : EVENT_ALARM_SLD)
                           : EVENT_ALARM_CLEAR;
    rec.description = QString("%1: %2").arg(active ? "ALARM" : "CLEAR", name);
    rec.detail = "";
    m_records.append(rec);
    emit recordAdded(rec);
}

QList<PrinterProtocol::TelegraphRecord> PrinterProtocol::recentRecords(int count) const
{
    int total = m_records.size();
    int start = qMax(0, total - count);
    return m_records.mid(start);
}

int PrinterProtocol::totalRecords() const
{
    return m_records.size();
}

void PrinterProtocol::clearRecords()
{
    m_records.clear();
}

QByteArray PrinterProtocol::buildPrintCommand(const TelegraphRecord &record) const
{
    // 构建 Modbus RTU 写命令框架
    // 实际发送由 ModbusInterface 处理
    Q_UNUSED(record)
    return QByteArray();
}

QByteArray PrinterProtocol::buildStatusQuery()
{
    // 功能码 0x03 (读保持寄存器) 读取打印机状态
    QByteArray cmd;
    cmd.append(static_cast<char>(PRINTER_SLAVE_ADDR));
    cmd.append(static_cast<char>(0x03));
    cmd.append(static_cast<char>((REG_PRINTER_STATUS >> 8) & 0xFF));
    cmd.append(static_cast<char>(REG_PRINTER_STATUS & 0xFF));
    cmd.append(static_cast<char>(0x00));
    cmd.append(static_cast<char>(0x01));
    return cmd;
}
