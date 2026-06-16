/*
 * @file lever_encoder.h
 * @brief 手柄编码器接口
 *
 * 手柄位置采集接口，支持模拟量输入(0-10V或4-20mA)和数字编码器
 * 将模拟量转换为手柄位置(rpm, -120~+120)
 *
 * 条件编译:
 *   定义 ACC20_NO_HARDWARE 时使用模拟数据 (Windows开发用)
 *   未定义时使用真实硬件ADC接口
 *
 * 对标 Kongsberg ACC20 系统LTU手柄编码器
 */
#ifndef LEVER_ENCODER_H
#define LEVER_ENCODER_H

#include <QObject>

class LtuConfig;

/// 手柄编码器
/// 负责采集手柄位置信号，支持模拟量(0-10V/4-20mA)和数字编码器
class LeverEncoder : public QObject {
    Q_OBJECT

public:
    /// 编码器类型
    enum EncoderType {
        ENCODER_ANALOG  = 0,  ///< 模拟量输入 (0-10V 或 4-20mA)
        ENCODER_DIGITAL = 1   ///< 数字编码器 (绝对值编码器)
    };

    /// 模拟量输入模式
    enum InputMode {
        INPUT_VOLTAGE  = 0,  ///< 电压模式 (0-10V)
        INPUT_CURRENT  = 1   ///< 电流模式 (4-20mA)
    };

    /// 构造函数
    /// @param config 配置引用
    /// @param parent Qt父对象
    explicit LeverEncoder(const LtuConfig &config, QObject *parent = nullptr);

    /// 析构函数
    ~LeverEncoder();

    /// 初始化硬件接口
    /// @return true=初始化成功
    bool initialize();

    /// 读取当前手柄位置
    /// @return 手柄位置 (rpm, -120 ~ +120)
    int readPosition();

    /// 获取编码器类型
    EncoderType encoderType() const { return m_encoderType; }

    /// 获取输入模式
    InputMode inputMode() const { return m_inputMode; }

    /// 获取原始模拟量值
    /// @return 原始ADC值 (0.0~10.0V 或 4.0~20.0mA)
    double rawValue() const { return m_rawValue; }

    // ===================== 测试/模拟接口 =====================

    /// 设置模拟手柄位置 (用于测试)
    /// @param position 手柄位置 (rpm, -120~+120)
    void setSimulatedPosition(int position);

    /// 设置模拟原始值 (用于测试)
    /// @param value 原始模拟量值
    void setSimulatedRawValue(double value);

signals:
    /// 手柄位置变化信号
    /// @param position 新位置 (rpm)
    void positionChanged(int position);

    /// 应急停车按钮触发信号
    void emergencyStopTriggered();

private:
    /// 从ADC读取原始值 (硬件模式)
    double readRawAdcValue();

    /// 将原始模拟量转换为手柄位置 (rpm)
    /// @param rawValue 原始值 (V 或 mA)
    /// @return 手柄位置 (rpm, -120~+120)
    double rawToPosition(double rawValue);

    // ---- 配置 ----
    const LtuConfig &m_config;    ///< 配置引用

    // ---- 编码器参数 ----
    EncoderType m_encoderType;    ///< 编码器类型
    InputMode   m_inputMode;      ///< 输入模式
    double      m_voltageMin;     ///< 最小电压 (V)
    double      m_voltageMax;     ///< 最大电压 (V)

    // ---- 当前值 ----
    double m_rawValue;            ///< 当前原始值
    int    m_position;            ///< 当前手柄位置 (rpm)

    // ---- 模拟模式 ----
    int    m_simulatedPosition;   ///< 模拟手柄位置
    bool   m_useSimulated;        ///< 是否使用模拟数据

    // ---- 硬件句柄 ----
#ifndef ACC20_NO_HARDWARE
    int m_adcFd;                  ///< ADC设备文件描述符
#endif
};

#endif // LEVER_ENCODER_H
