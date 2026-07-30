#ifndef ACC20_CAN_PROTOCOL_H
#define ACC20_CAN_PROTOCOL_H

#include <cstdint>
#include <cstring>
#include <type_traits>
#include <QByteArray>
#include <QString>

// ============================================================
// ACC20 分布式主机遥控系统 — 公共 CAN 协议定义
// 基于 CAN 2.0B (29-bit 扩展帧) 格式
// 仿照 Kongsberg AC C20 系统 DPU 节点通信协议
//
// CAN ID 编码 (29-bit):
//   bits 28-21: 功能类型 (8-bit)
//   bits 20-13: 源节点   (8-bit)
//   bits 12-5:  目标节点 (8-bit)
//   bits 4-0:   子类型   (5-bit)
// ============================================================

#pragma pack(push, 1)

// ===================== DPU 节点 ID 枚举 =====================
// 与 AC C20 手册 Nodes 页面一致，系统共 12 个节点地址
enum DpuNodeId : uint8_t {
    NODE_BROADCAST = 0x00,  ///< 广播地址
    NODE_ESU       = 0x01,  ///< Engine Safety Unit (发动机安全单元)
    NODE_RPMU1     = 0x02,  ///< RPM Detector Unit 1 (转速检测单元1)
    NODE_RPMU2     = 0x03,  ///< RPM Detector Unit 2 (转速检测单元2, 冗余)
    NODE_DGU       = 0x04,  ///< Digital Governor Unit (数字调速单元)
    NODE_MEI       = 0x05,  ///< Main Engine Interface Unit (主机接口单元)
    NODE_LTU       = 0x06,  ///< Lever Telegraph Unit (手柄车钟单元)
    NODE_LTU2      = 0x07,  ///< LTU 冗余/侧翼单元
    NODE_PBT       = 0x08,  ///< Pushbutton Telegraph (按钮车钟)
    NODE_MPP       = 0x09,  ///< Multi-Purpose Panel (多功能面板)
    NODE_ACP       = 0x0A,  ///< AutoChief Control Panel (驾驶台控制面板)
    NODE_BWU       = 0x0B,  ///< Bridge Wing Unit (翼台单元, 可选扩展)
    NODE_LCP       = 0x0C   ///< Local Control Panel (机旁控制面板)
};

// ===================== 工具函数前向声明 =====================
QString dpuNodeName(DpuNodeId id);
bool isKnownDpuNode(DpuNodeId id, bool allowBroadcast = true);

// ===================== CAN 功能类型枚举 =====================
enum CanFunctionType : uint8_t {
    CAN_FUNC_RPM_DATA      = 0x10,  ///< 转速数据 (RPMU -> ACP/DGU)
    CAN_FUNC_PRESSURE_DATA = 0x20,  ///< 压力/模拟量数据 (MEI -> ACP/DGU)
    CAN_FUNC_FUEL_DATA     = 0x21,  ///< 燃油指数数据 (DGU -> ACP)
    CAN_FUNC_STATUS_DATA   = 0x30,  ///< 节点状态数据 (各DPU -> 广播)
    CAN_FUNC_ALARM_DATA    = 0x40,  ///< 报警数据 (ESU/MEI -> ACP)
    CAN_FUNC_COMMAND       = 0x50,  ///< 控制命令 (ACP -> 各DPU)
    CAN_FUNC_HEARTBEAT     = 0x60,  ///< 心跳报文 (各DPU -> 广播)
    CAN_FUNC_TRANSFER_REQ  = 0x70,  ///< 控制权切换请求
    CAN_FUNC_TELEGRAPH     = 0x80,  ///< 车钟/副车钟数据 (LTU -> ACP)
    CAN_FUNC_ENGINE_CMD    = 0x90   ///< 主机控制命令 (ACP -> MEI/ESU)
};

// ===================== CAN 消息数据结构 =====================
// 所有消息均为 8 字节，使用 #pragma pack(1) 保证内存对齐

/// 转速数据消息 (CAN_FUNC_RPM_DATA, 8 bytes)
/// 来源: RPMU1/RPMU2 -> 目标: ACP, DGU
struct CanMsgRpm {
    int16_t  currentRpm;    ///< bytes 0-1: 实际转速 (-120 ~ +120 rpm)
    int16_t  setpointRpm;   ///< bytes 2-3: 设定转速
    uint8_t  direction;      ///< byte 4: 0=停车, 1=正车, 2=倒车
    uint8_t  status;         ///< byte 5: 0=无效, 1=有效
    uint8_t  reserved[2];    ///< bytes 6-7: 保留
};

/// 压力/模拟量数据消息 (CAN_FUNC_PRESSURE_DATA, 8 bytes)
/// 来源: MEI -> 目标: ACP
struct CanMsgPressure {
    int16_t  startAirPressure;   ///< bytes 0-1: 起动空气压力 (0~40 bar, 精度0.1)
    int16_t  scavengePressure;   ///< bytes 2-3: 扫气压力 (备用)
    uint8_t  status;              ///< byte 4: 传感器状态
    uint8_t  reserved[3];        ///< bytes 5-7: 保留
};

/// 燃油指数数据消息 (CAN_FUNC_FUEL_DATA, 8 bytes)
/// 来源: DGU -> 目标: ACP
struct CanMsgFuel {
    int16_t  fuelIndex;        ///< bytes 0-1: 燃油指数 (0~100%)
    int16_t  fuelRack;         ///< bytes 2-3: 油门齿条位置 (备用)
    uint8_t  fuelLimitActive;  ///< byte 4: 燃油限制激活标志
    uint8_t  reserved[3];      ///< bytes 5-7: 保留
};

/// 状态数据消息 (CAN_FUNC_STATUS_DATA, 8 bytes)
/// 各 DPU 周期发送自身状态
struct CanMsgStatus {
    uint8_t  nodeState;      ///< byte 0: 节点状态 (DpuNodeState)
    uint8_t  canAState;      ///< byte 1: CAN A 总线状态 (CanBusState)
    uint8_t  canBState;      ///< byte 2: CAN B 总线状态 (CanBusState)
    uint8_t  firmwareMajor;  ///< byte 3: 固件主版本号
    uint8_t  firmwareMinor;  ///< byte 4: 固件次版本号
    uint8_t  reserved[3];    ///< bytes 5-7: 保留
};

/// 报警数据消息 (CAN_FUNC_ALARM_DATA, 8 bytes)
/// 来源: ESU/MEI -> 目标: ACP
struct CanMsgAlarm {
    uint16_t alarmId;        ///< bytes 0-1: 报警 ID
    uint8_t  alarmType;      ///< byte 2: 报警类型 (AlarmType)
    uint8_t  alarmState;     ///< byte 3: 0=未激活, 1=激活, 2=已确认
    uint8_t  cancellable;    ///< byte 4: 0=不可取消, 1=可取消
    uint8_t  reserved[3];    ///< bytes 5-7: 保留
};

/// 车钟数据消息 (CAN_FUNC_TELEGRAPH, 8 bytes)
/// 来源: LTU -> 目标: ACP, 其他 LTU
struct CanMsgTelegraph {
    int16_t  leverPosition;  ///< bytes 0-1: 手柄位置 (-120 ~ +120)
    uint8_t  gear;           ///< byte 2: 挡位 (TelegraphGear, 0~10)
    uint8_t  auxState;       ///< byte 3: 辅车钟状态 (AuxTelegraphState)
    uint8_t  inCommand;      ///< byte 4: 0=否, 1=该LTU具有控制权
    uint8_t  reserved[3];    ///< bytes 5-7: 保留
};

/// 控制权切换请求消息 (CAN_FUNC_TRANSFER_REQ, 8 bytes)
/// 双向: 请求方 -> 目标节点
struct CanMsgTransferReq {
    uint8_t  fromPosition;   ///< byte 0: 当前控制位置 (ControlPosition)
    uint8_t  toPosition;     ///< byte 1: 目标控制位置 (ControlPosition)
    uint8_t  requestType;    ///< byte 2: TransferRequestType
    uint16_t transactionId;  ///< bytes 3-4: 切换事务号
    uint16_t stateVersion;   ///< bytes 5-6: 控制权状态版本
    uint8_t  flags;          ///< byte 7: bit0=机旁强制切换
};

/// 心跳消息 (CAN_FUNC_HEARTBEAT, 8 bytes)
/// 各 DPU 周期广播
struct CanMsgHeartbeat {
    uint8_t  nodeId;         ///< byte 0: 发送节点 ID
    uint8_t  canAStatus;     ///< byte 1: CAN A 状态
    uint8_t  canBStatus;     ///< byte 2: CAN B 状态
    uint8_t  uptime;         ///< byte 3: 运行时间 (单位: 100ms, 循环0~25)
    uint8_t  reserved[4];    ///< bytes 4-7: 保留
};

/// 主机控制命令消息 (CAN_FUNC_ENGINE_CMD, 8 bytes)
/// 来源: ACP -> 目标: MEI/ESU
struct CanMsgEngineCmd {
    uint8_t  commandType;      ///< byte 0: 命令类型 (EngineCommandType)
    int16_t  targetRpm;        ///< bytes 1-2: 目标转速 (仅 CMD_SET_RPM)
    uint8_t  targetDirection;  ///< byte 3: 目标方向 (仅 CMD_REVERSE)
    uint8_t  param1;           ///< byte 4: 附加参数1
    uint8_t  param2;           ///< byte 5: 附加参数2
    uint8_t  reserved[2];      ///< bytes 6-7: 保留
};

/// 转换开关状态消息 (用于 CAN_FUNC_STATUS_DATA 扩展, 8 bytes)
/// 来源: MEI/MPP -> 目标: 广播
/// 用于同步机旁和集控室转换开关状态
struct CanMsgSwitchState {
    uint8_t  localSwitch;      ///< byte 0: 机旁转换开关位置 (LocalSwitchPosition)
    uint8_t  ecrSwitch;        ///< byte 1: 集控室转换开关位置 (EcrSwitchPosition)
    uint8_t  currentControl;   ///< byte 2: 当前控制位置 (ControlPosition)
    uint8_t  reserved[5];      ///< bytes 3-7: 保留
};

#pragma pack(pop)

static_assert(sizeof(CanMsgRpm) == 8, "CanMsgRpm must be 8 bytes");
static_assert(sizeof(CanMsgPressure) == 8, "CanMsgPressure must be 8 bytes");
static_assert(sizeof(CanMsgFuel) == 8, "CanMsgFuel must be 8 bytes");
static_assert(sizeof(CanMsgStatus) == 8, "CanMsgStatus must be 8 bytes");
static_assert(sizeof(CanMsgAlarm) == 8, "CanMsgAlarm must be 8 bytes");
static_assert(sizeof(CanMsgTelegraph) == 8, "CanMsgTelegraph must be 8 bytes");
static_assert(sizeof(CanMsgTransferReq) == 8, "CanMsgTransferReq must be 8 bytes");
static_assert(sizeof(CanMsgHeartbeat) == 8, "CanMsgHeartbeat must be 8 bytes");
static_assert(sizeof(CanMsgEngineCmd) == 8, "CanMsgEngineCmd must be 8 bytes");
static_assert(sizeof(CanMsgSwitchState) == 8, "CanMsgSwitchState must be 8 bytes");

template<typename T>
QByteArray encodeCanPayload(const T &message)
{
    static_assert(std::is_trivially_copyable<T>::value,
                  "CAN payload must be trivially copyable");
    static_assert(sizeof(T) <= 8, "CAN payload must be <= 8 bytes");
    QByteArray payload(8, '\0');
    std::memcpy(payload.data(), &message, sizeof(T));
    return payload;
}

template<typename T>
bool decodeCanPayload(const QByteArray &payload, T &message)
{
    static_assert(std::is_trivially_copyable<T>::value,
                  "CAN payload must be trivially copyable");
    static_assert(sizeof(T) <= 8, "CAN payload must be <= 8 bytes");
    std::memset(&message, 0, sizeof(T));
    if (payload.size() < static_cast<int>(sizeof(T))) {
        return false;
    }
    std::memcpy(&message, payload.constData(), sizeof(T));
    return true;
}

// ===================== 通用 CAN 帧结构 =====================
struct CanFrame {
    uint32_t id = 0;        ///< 29-bit CAN ID (扩展帧格式)
    uint8_t  dlc = 0;       ///< 数据长度 (0~8)
    uint8_t  data[8] = {};  ///< 数据负载

    /// 解析 CAN ID 中的功能类型字段
    CanFunctionType funcType() const {
        return static_cast<CanFunctionType>((id >> 21) & 0xFF);
    }

    /// 解析 CAN ID 中的源节点字段
    DpuNodeId sourceNode() const {
        return static_cast<DpuNodeId>((id >> 13) & 0xFF);
    }

    /// 解析 CAN ID 中的目标节点字段
    DpuNodeId targetNode() const {
        return static_cast<DpuNodeId>((id >> 5) & 0xFF);
    }

    /// 解析 CAN ID 中的子类型字段
    uint8_t subType() const {
        return static_cast<uint8_t>(id & 0x1F);
    }

    /// 静态方法: 构造 29-bit CAN ID
    /// @param func  功能类型
    /// @param src   源节点 ID
    /// @param dst   目标节点 ID
    /// @param sub   子类型 (默认 0)
    /// @return 29-bit CAN ID
    static uint32_t makeCanId(CanFunctionType func, DpuNodeId src,
                              DpuNodeId dst, uint8_t sub = 0) {
        return (static_cast<uint32_t>(func) << 21)
             | (static_cast<uint32_t>(src)  << 13)
             | (static_cast<uint32_t>(dst)  << 5)
             | (static_cast<uint32_t>(sub)  & 0x1F);
    }

    /// 通过 memcpy 将数据负载解码为值，避免 ARM 上的未对齐访问。
    /// DLC 不足时返回零初始化结果；需要区分错误时使用 decode()。
    template<typename T>
    T as() const {
        T value{};
        decode(value);
        return value;
    }

    /// 安全解码数据负载。
    template<typename T>
    bool decode(T &value) const {
        static_assert(std::is_trivially_copyable<T>::value,
                      "CAN payload must be trivially copyable");
        static_assert(sizeof(T) <= 8, "CAN payload must be <= 8 bytes");
        std::memset(&value, 0, sizeof(T));
        if (dlc < sizeof(T)) {
            return false;
        }
        std::memcpy(&value, data, sizeof(T));
        return true;
    }

    /// 从结构体填充数据负载
    template<typename T>
    void from(const T &msg) {
        static_assert(std::is_trivially_copyable<T>::value,
                      "CAN payload must be trivially copyable");
        static_assert(sizeof(T) <= 8, "CAN payload must be <= 8 bytes");
        std::memset(data, 0, 8);
        std::memcpy(data, &msg, sizeof(T));
        dlc = sizeof(T);
    }

    /// 打印调试信息
    QString toString() const {
        return QString("CAN ID=0x%1  SRC=%2(0x%3)  DST=%4(0x%5)  FUNC=0x%6  SUB=%7  DLC=%8")
            .arg(id, 8, 16, QChar('0'))
            .arg(dpuNodeName(sourceNode()))
            .arg(static_cast<int>(sourceNode()), 2, 16, QChar('0'))
            .arg(dpuNodeName(targetNode()))
            .arg(static_cast<int>(targetNode()), 2, 16, QChar('0'))
            .arg(static_cast<int>(funcType()), 2, 16, QChar('0'))
            .arg(subType())
            .arg(dlc);
    }
};

/// 控制权事务报文类型。0~2 保持与既有报文兼容。
enum TransferRequestType : uint8_t {
    TRANSFER_REQUEST = 0,
    TRANSFER_ACCEPT  = 1,
    TRANSFER_REJECT  = 2,
    TRANSFER_COMMIT  = 3,
    TRANSFER_CANCEL  = 4,
    TRANSFER_FORCE   = 5
};

// ===================== DPU 节点状态枚举 =====================
enum DpuNodeState : uint8_t {
    DPU_NOT_READY = 0,  ///< 未就绪
    DPU_READY     = 1,  ///< 就绪
    DPU_ACTIVE    = 2,  ///< 激活/工作中
    DPU_FAULT     = 3,  ///< 故障
    DPU_OFFLINE   = 4   ///< 离线
};

// ===================== CAN 总线状态枚举 =====================
enum CanBusState : uint8_t {
    CAN_BUS_ACTIVE     = 0,  ///< 正常工作
    CAN_BUS_HOT_BACKUP = 1,  ///< 热备份
    CAN_BUS_FAULT      = 2,  ///< 故障
    CAN_BUS_OFFLINE    = 3   ///< 离线
};

// ===================== 控制位置枚举 =====================
enum ControlPosition : uint8_t {
    CONTROL_LOCAL   = 0,  ///< 机旁控制 (优先级最高)
    CONTROL_ECR     = 1,  ///< 集控室控制
    CONTROL_BRIDGE  = 2   ///< 驾驶台控制 (优先级最低)
};

// ===================== 转换开关位置枚举 =====================
// 机旁转换开关: Local/Remote
enum LocalSwitchPosition : uint8_t {
    LOCAL_SWITCH_LOCAL   = 0,  ///< 机旁位置 - 机旁控制
    LOCAL_SWITCH_REMOTE  = 1   ///< 遥控位置 - 允许ECR/Bridge控制
};

// 集控室转换开关: ECR/BR
enum EcrSwitchPosition : uint8_t {
    ECR_SWITCH_ECR    = 0,  ///< 集控室位置 - ECR控制
    ECR_SWITCH_BRIDGE = 1   ///< 驾驶台位置 - Bridge控制
};

// ===================== 辅车钟状态枚举 =====================
enum AuxTelegraphState : uint8_t {
    AUX_FWE = 0,  ///< 完车 (Finished With Engine)
    AUX_SBE = 1,  ///< 备车 (Stand By Engine)
    AUX_NAV = 2   ///< 定速航行 (At Sea / Navigation)
};

// ===================== 车钟挡位枚举 (11挡) =====================
// 对标 AC C20 图 9-6 单手柄复合车钟面板
enum TelegraphGear : uint8_t {
    TG_NAV_FULL         = 0,   ///< 正车 — 海上全速 (Navigation Full)     +120 rpm
    TG_FULL_AHEAD       = 1,   ///< 正车 — 全速 (Full)                   +96 rpm
    TG_HALF_AHEAD       = 2,   ///< 正车 — 半速 (Half)                   +72 rpm
    TG_SLOW_AHEAD       = 3,   ///< 正车 — 慢速 (Slow)                   +48 rpm
    TG_DEAD_SLOW_AHEAD  = 4,   ///< 正车 — 微速 (Dead Slow)               +24 rpm
    TG_STOP             = 5,   ///< 停车 (Stop)                            0 rpm
    TG_DEAD_SLOW_ASTERN = 6,   ///< 倒车 — 微速 (Dead Slow)               -24 rpm
    TG_SLOW_ASTERN      = 7,   ///< 倒车 — 慢速 (Slow)                   -48 rpm
    TG_HALF_ASTERN      = 8,   ///< 倒车 — 半速 (Half)                   -72 rpm
    TG_FULL_ASTERN      = 9,   ///< 倒车 — 全速 (Full)                   -96 rpm
    TG_EMERG_ASTERN     = 10   ///< 倒车 — 应急倒车 (Emergency Astern)   -120 rpm
};

// ===================== 报警类型枚举 =====================
enum AlarmType : uint8_t {
    ALARM_NONE      = 0,  ///< 无报警 / 无效
    ALARM_WARNING   = 1,  ///< 警告 (普通报警)
    ALARM_SLOW_DOWN = 2,  ///< 故障降速
    ALARM_SHUT_DOWN = 3   ///< 故障停车
};

// ===================== 主机命令类型枚举 =====================
enum EngineCommandType : uint8_t {
    CMD_START            = 1,  ///< 起动主机
    CMD_STOP             = 2,  ///< 停止主机
    CMD_REVERSE          = 3,  ///< 换向
    CMD_SET_RPM          = 4,  ///< 设定转速
    CMD_ESTOP            = 5,  ///< 紧急停车
    CMD_CANCEL_SLOWDOWN  = 6,  ///< 取消降速
    CMD_CANCEL_SHUTDOWN  = 7,  ///< 取消停车
    CMD_SLOW_DOWN        = 8   ///< 故障降速
};

// ===================== 工具函数声明 =====================

/// 节点 ID 转名称 (英文缩写)
QString dpuNodeName(DpuNodeId id);

/// 节点 ID 转描述 (英文全称)
QString dpuNodeDescription(DpuNodeId id);

/// 节点状态转字符串
QString dpuStateString(DpuNodeState s);

/// CAN 总线状态转字符串
QString canBusStateString(CanBusState s);

/// 挡位对应的标称转速 (rpm)
int gearNominalRpm(TelegraphGear g);

/// 挡位方向 (1=正车, 0=停车, -1=倒车)
int gearDirection(TelegraphGear g);

/// 连续值 → 挡位映射（带滞回）
TelegraphGear valueToGear(int value, TelegraphGear prevGear, int hysteresis = 4);

/// 挡位函数在实现文件中提供，避免在头文件中重复定义

/// 挡位名称 (中文)
QString gearNameCN(TelegraphGear g);

/// 挡位名称 (英文缩写)
QString gearNameShort(TelegraphGear g);

/// 控制位置名称 (中文)
inline QString controlPositionCN(ControlPosition pos) {
    switch (pos) {
    case CONTROL_LOCAL:  return QStringLiteral("机旁");
    case CONTROL_ECR:    return QStringLiteral("集控室");
    case CONTROL_BRIDGE: return QStringLiteral("驾驶台");
    }
    return QStringLiteral("未知");
}

/// 机旁转换开关位置名称 (中文)
inline QString localSwitchCN(LocalSwitchPosition pos) {
    switch (pos) {
    case LOCAL_SWITCH_LOCAL:  return QStringLiteral("机旁");
    case LOCAL_SWITCH_REMOTE: return QStringLiteral("遥控");
    }
    return QStringLiteral("未知");
}

/// 集控室转换开关位置名称 (中文)
inline QString ecrSwitchCN(EcrSwitchPosition pos) {
    switch (pos) {
    case ECR_SWITCH_ECR:    return QStringLiteral("集控室");
    case ECR_SWITCH_BRIDGE: return QStringLiteral("驾驶台");
    }
    return QStringLiteral("未知");
}

/// 报警类型名称 (中文)
inline QString alarmTypeCN(AlarmType type) {
    switch (type) {
    case ALARM_NONE:      return QStringLiteral("无报警");
    case ALARM_WARNING:   return QStringLiteral("警告");
    case ALARM_SLOW_DOWN: return QStringLiteral("故障降速");
    case ALARM_SHUT_DOWN: return QStringLiteral("故障停车");
    }
    return QStringLiteral("未知");
}

/// 主机命令名称 (中文)
inline QString engineCommandCN(EngineCommandType cmd) {
    switch (cmd) {
    case CMD_START:           return QStringLiteral("起动");
    case CMD_STOP:            return QStringLiteral("停止");
    case CMD_REVERSE:         return QStringLiteral("换向");
    case CMD_SET_RPM:         return QStringLiteral("设定转速");
    case CMD_ESTOP:           return QStringLiteral("紧急停车");
    case CMD_CANCEL_SLOWDOWN: return QStringLiteral("取消降速");
    case CMD_CANCEL_SHUTDOWN: return QStringLiteral("取消停车");
    case CMD_SLOW_DOWN:       return QStringLiteral("故障降速");
    }
    return QStringLiteral("未知");
}

#endif // ACC20_CAN_PROTOCOL_H
