#ifndef ACC20_FUEL_ACTUATOR_H
#define ACC20_FUEL_ACTUATOR_H

#include <QObject>

// ============================================================
// ACC20 数字调速器DPU — 燃油执行器接口
// 负责控制燃油泵/油门齿条位置
//
// 条件编译:
//   定义 ACC20_NO_HARDWARE 时使用模拟输出 (Windows开发用)
//   未定义时使用实际硬件 IO
// ============================================================

class FuelActuator : public QObject {
    Q_OBJECT

public:
    /// 构造函数
    /// @param parent Qt 父对象
    explicit FuelActuator(QObject *parent = nullptr);

    /// 初始化执行器接口
    bool initialize();

    // ===================== 燃油控制 =====================

    /// 设置燃油指数 (油门位置)
    /// @param fuelIndex 燃油指数 (0~100%)
    void setFuelIndex(double fuelIndex);

    /// 紧急断油
    void emergencyFuelCut();

    /// 复位执行器
    void reset();

    // ===================== 状态查询 =====================

    /// 当前燃油指数设定值
    double fuelIndex() const { return m_fuelIndex; }

    /// 当前油门齿条实际位置 (反馈)
    double rackPosition() const { return m_rackPosition; }

    /// 燃油限制是否激活
    bool fuelLimitActive() const { return m_fuelLimitActive; }

    // ===================== 燃油限制管理 =====================

    /// 设置燃油限制值 (0~100%)
    /// @param limit 限制值 (100=无限制)
    void setFuelLimit(double limit);

    /// 获取当前燃油限制值
    double fuelLimit() const { return m_fuelLimit; }

    /// 清除燃油限制
    void clearFuelLimit();

signals:
    /// 燃油指数变化信号
    /// @param index 当前燃油指数
    void fuelIndexChanged(double index);

    /// 燃油限制激活信号
    /// @param active 是否激活
    /// @param limit  限制值
    void fuelLimitChanged(bool active, double limit);

private:
    /// 写入硬件输出
    void writeOutput(double value);

    // ---- 燃油控制 ----
    double m_fuelIndex;        ///< 燃油指数设定值 (0~100%)
    double m_rackPosition;     ///< 油门齿条实际位置 (0~100%)

    // ---- 燃油限制 ----
    bool   m_fuelLimitActive; ///< 燃油限制激活标志
    double m_fuelLimit;       ///< 燃油限制值
};

#endif // ACC20_FUEL_ACTUATOR_H
