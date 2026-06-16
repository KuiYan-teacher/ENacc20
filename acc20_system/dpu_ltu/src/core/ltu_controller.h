/*
 * @file ltu_controller.h
 * @brief 车钟控制器
 *
 * 车钟DPU的核心控制器，继承自DpuBase（来自common/dpu_base.h）
 * 聚合: LeverEncoder (手柄编码器)
 * 负责采集手柄位置、转换为挡位、发送车钟数据到CAN总线
 *
 * 节点ID: NODE_LTU(0x06) 或 NODE_LTU2(0x07)
 * 对标 Kongsberg ACC20 系统LTU(Lever Telegraph Unit)
 *
 * 功能:
 *   - 采集手柄位置信号(模拟量/编码器)
 *   - 将手柄位置转换为车钟挡位(11挡)
 *   - 通过CAN总线发送车钟数据(CAN_FUNC_TELEGRAPH)
 *   - 控制位置按钮采集(Bridge/ECR/Local)
 *   - 辅车钟按钮采集(At Sea/Stand By/FWE)
 *   - 应急停车按钮采集
 *   - WRONG WAY指示灯控制
 */
#ifndef LTU_CONTROLLER_H
#define LTU_CONTROLLER_H

#include <QObject>
#include <QTimer>

#include "dpu_base.h"
#include "can_protocol.h"

class LeverEncoder;
class LtuConfig;

/// 车钟控制器
/// 作为车钟DPU的"大脑"，协调手柄编码器、CAN通信、按钮采集
class LtuController : public DpuBase {
    Q_OBJECT

public:
    /// 构造函数
    /// @param nodeId 节点ID (NODE_LTU 或 NODE_LTU2)
    /// @param config 配置管理器引用
    /// @param parent Qt父对象
    explicit LtuController(DpuNodeId nodeId, const LtuConfig &config,
                           QObject *parent = nullptr);

    /// 析构函数
    ~LtuController();

    // ===================== DpuBase 纯虚接口实现 =====================

    /// 初始化车钟DPU (加载配置、启动定时器、初始化编码器)
    bool initialize() override;

    /// 处理接收到的CAN帧
    /// @param frame CAN帧
    void processCanFrame(const CanFrame &frame) override;

    /// 获取本节点ID (根据配置返回NODE_LTU或NODE_LTU2)
    DpuNodeId getNodeId() const override;

    // ===================== 公共方法 =====================

    /// 获取当前手柄位置 (rpm, -120 ~ +120)
    int leverPosition() const { return m_leverPosition; }

    /// 获取当前挡位
    TelegraphGear currentGear() const { return m_currentGear; }

    /// 获取辅车钟状态
    AuxTelegraphState auxState() const { return m_auxState; }

    /// 是否具有控制权
    bool inCommand() const { return m_inCommand; }

    /// 获取编码器实例
    LeverEncoder *encoder() const { return m_encoder; }

    // ===================== 测试/模拟接口 =====================

    /// 设置手柄位置 (用于测试/模拟)
    void setLeverPosition(int position);

    /// 设置辅车钟状态 (用于测试/模拟)
    void setAuxState(AuxTelegraphState state);

    /// 触发应急停车 (用于测试/模拟)
    void triggerEmergencyStop();

    /// 设置控制权状态 (用于测试/模拟)
    void setInCommand(bool inCommand);

signals:
    /// 手柄位置变化信号
    /// @param position 手柄位置 (rpm)
    /// @param gear     当前挡位
    void leverPositionChanged(int position, TelegraphGear gear);

    /// 应急停车触发信号
    void emergencyStopTriggered();

    /// 辅车钟状态变化信号
    /// @param state 新的辅车钟状态
    void auxStateChanged(AuxTelegraphState state);

    /// WRONG WAY指示灯状态变化
    /// @param on true=点亮, false=熄灭
    void wrongWayIndicatorChanged(bool on);

    /// 控制权状态变化
    /// @param inCommand true=具有控制权
    void commandStateChanged(bool inCommand);

protected slots:
    /// 数据刷新定时器槽 — 周期性发送车钟数据
    void onDataRefresh() override;

private:
    /// 初始化信号连接
    void connectSignals();

    /// 从编码器读取手柄位置并更新
    void readLeverPosition();

    /// 将手柄位置转换为挡位 (带滞回)
    /// @param position 手柄位置 (rpm)
    /// @return 对应挡位
    TelegraphGear positionToGear(int position);

    /// 发送车钟数据到CAN总线
    void sendTelegraphData();

    /// 发送应急停车消息到CAN总线
    void sendEmergencyStop();

    /// 处理控制权状态消息
    void handleCommandState(const CanFrame &frame);

    /// 处理WRONG WAY指示消息
    void handleWrongWay(const CanFrame &frame);

    // ---- 配置 ----
    const LtuConfig &m_config;   ///< 配置引用

    // ---- 手柄编码器 ----
    LeverEncoder *m_encoder;      ///< 手柄编码器实例

    // ---- 当前状态 ----
    int              m_leverPosition;  ///< 当前手柄位置 (rpm, -120~+120)
    TelegraphGear    m_currentGear;   ///< 当前挡位
    AuxTelegraphState m_auxState;     ///< 辅车钟状态
    bool             m_inCommand;     ///< 是否具有控制权

    // ---- 按钮状态 ----
    bool m_emergencyStopPressed;     ///< 应急停车按钮状态
    bool m_wrongWayIndicatorOn;      ///< WRONG WAY指示灯状态

    // ---- 滞回参数 ----
    int m_hysteresis;                ///< 滞回阈值 (rpm)
};

#endif // LTU_CONTROLLER_H
