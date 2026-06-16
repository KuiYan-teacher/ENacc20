/*
 * @file lever_encoder.cpp
 * @brief 手柄编码器实现
 *
 * 手柄位置采集实现，支持模拟量输入(0-10V或4-20mA)
 * 将模拟量线性映射为手柄位置(-120~+120 rpm)
 *
 * 映射关系:
 *   0V  (或4mA)  -> -120 rpm (倒车应急)
 *   5V  (或12mA) ->    0 rpm (停车)
 *   10V (或20mA) -> +120 rpm (正车全速)
 */
#include "lever_encoder.h"
#include "../config/ltu_config.h"

#include <QDebug>
#include <cmath>

#ifndef ACC20_NO_HARDWARE
#include <fcntl.h>
#include <unistd.h>
#include <sys/ioctl.h>
#endif

// ============================================================
// 构造/析构
// ============================================================

LeverEncoder::LeverEncoder(const LtuConfig &config, QObject *parent)
    : QObject(parent)
    , m_config(config)
    , m_encoderType(ENCODER_ANALOG)
    , m_inputMode(INPUT_VOLTAGE)
    , m_voltageMin(0.0)
    , m_voltageMax(10.0)
    , m_rawValue(5.0)
    , m_position(0)
    , m_simulatedPosition(0)
    , m_useSimulated(false)
#ifndef ACC20_NO_HARDWARE
    , m_adcFd(-1)
#endif
{
    // 从配置读取编码器参数
    QString typeStr = config.encoderType().toLower();
    if (typeStr == "digital") {
        m_encoderType = ENCODER_DIGITAL;
    } else {
        m_encoderType = ENCODER_ANALOG;
    }

    QString modeStr = config.inputMode().toLower();
    if (modeStr == "current") {
        m_inputMode = INPUT_CURRENT;
    } else {
        m_inputMode = INPUT_VOLTAGE;
    }

    m_voltageMin = config.voltageMin();
    m_voltageMax = config.voltageMax();
}

LeverEncoder::~LeverEncoder()
{
#ifndef ACC20_NO_HARDWARE
    if (m_adcFd >= 0) {
        ::close(m_adcFd);
        m_adcFd = -1;
    }
#endif
}

// ============================================================
// 初始化
// ============================================================

bool LeverEncoder::initialize()
{
#ifdef ACC20_NO_HARDWARE
    qDebug() << "[LeverEncoder] 无硬件模式: 使用模拟数据";
    m_useSimulated = true;
    return true;
#else
    qDebug() << "[LeverEncoder] 初始化硬件ADC接口..."
             << "类型:" << (m_encoderType == ENCODER_ANALOG ? "模拟量" : "数字")
             << "模式:" << (m_inputMode == INPUT_VOLTAGE ? "电压" : "电流");

    if (m_encoderType == ENCODER_ANALOG) {
        // 打开ADC设备 (Linux /sys/bus/iio/devices/)
        // 实际硬件路径取决于平台
        m_adcFd = ::open("/sys/bus/iio/devices/iio:device0/in_voltage_raw",
                         O_RDONLY);
        if (m_adcFd < 0) {
            qWarning() << "[LeverEncoder] ADC设备打开失败, 切换到模拟模式";
            m_useSimulated = true;
            return false;
        }
        m_useSimulated = false;
        qDebug() << "[LeverEncoder] ADC设备打开成功";
    } else {
        // 数字编码器初始化 (SPI/I2C)
        // TODO: 实现数字编码器接口
        m_useSimulated = true;
        qDebug() << "[LeverEncoder] 数字编码器暂未实现, 使用模拟模式";
    }

    return true;
#endif
}

// ============================================================
// 位置读取
// ============================================================

int LeverEncoder::readPosition()
{
    if (m_useSimulated) {
        m_position = m_simulatedPosition;
        return m_position;
    }

    // 从ADC读取原始值
    m_rawValue = readRawAdcValue();

    // 转换为手柄位置
    double pos = rawToPosition(m_rawValue);

    // 限制范围
    m_position = static_cast<int>(qBound(-120.0, pos, 120.0));

    return m_position;
}

double LeverEncoder::readRawAdcValue()
{
#ifndef ACC20_NO_HARDWARE
    if (m_adcFd >= 0) {
        char buf[32] = {0};
        ::lseek(m_adcFd, 0, SEEK_SET);
        ssize_t n = ::read(m_adcFd, buf, sizeof(buf) - 1);
        if (n > 0) {
            buf[n] = '\0';
            // ADC原始值 (0~4095 for 12-bit ADC)
            int adcRaw = QString(buf).trimmed().toInt();
            // 转换为电压值
            return (static_cast<double>(adcRaw) / 4095.0) * m_voltageMax;
        }
    }
#endif
    return m_rawValue;
}

double LeverEncoder::rawToPosition(double rawValue)
{
    // 线性映射: rawMin -> -120, rawMax -> +120
    // 电压模式: 0V -> -120, 10V -> +120
    // 电流模式: 4mA -> -120, 20mA -> +120

    double rawMin, rawMax;

    if (m_inputMode == INPUT_CURRENT) {
        rawMin = 4.0;   // 4mA
        rawMax = 20.0;  // 20mA
    } else {
        rawMin = m_voltageMin;  // 0V
        rawMax = m_voltageMax;  // 10V
    }

    // 归一化到 0.0~1.0
    double normalized = (rawValue - rawMin) / (rawMax - rawMin);
    normalized = qBound(0.0, normalized, 1.0);

    // 映射到 -120~+120
    return (normalized * 240.0) - 120.0;
}

// ============================================================
// 测试/模拟接口
// ============================================================

void LeverEncoder::setSimulatedPosition(int position)
{
    m_simulatedPosition = qBound(-120, position, 120);
    m_useSimulated = true;

    // 反向计算原始值 (用于调试显示)
    double normalized = (static_cast<double>(m_simulatedPosition) + 120.0) / 240.0;

    if (m_inputMode == INPUT_CURRENT) {
        m_rawValue = 4.0 + normalized * 16.0;
    } else {
        m_rawValue = m_voltageMin + normalized * (m_voltageMax - m_voltageMin);
    }

    emit positionChanged(m_simulatedPosition);
}

void LeverEncoder::setSimulatedRawValue(double value)
{
    m_rawValue = value;
    m_useSimulated = true;

    int pos = static_cast<int>(rawToPosition(value));
    pos = qBound(-120, pos, 120);
    m_simulatedPosition = pos;

    emit positionChanged(m_simulatedPosition);
}
