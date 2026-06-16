#ifndef ACC20_ENUMS_H
#define ACC20_ENUMS_H

// ============================================================
// ACC20 公共枚举定义
// 包含系统中共用的枚举类型
// ============================================================

#include <can_protocol.h>

// ============================================================
// 转速方向枚举 (can_protocol.h 中未定义)
// ============================================================
enum EngineDirection : uint8_t {
    ENGINE_DIR_STOP    = 0x00,  ///< 停车
    ENGINE_DIR_AHEAD   = 0x01,  ///< 正车
    ENGINE_DIR_ASIDE   = 0x02   ///< 倒车
};

// ============================================================
// 燃油限制状态枚举 (can_protocol.h 中未定义)
// ============================================================
enum FuelLimitState : uint8_t {
    FUEL_LIMIT_NONE         = 0x00,  ///< 无限制
    FUEL_LIMIT_OVERRIDE     = 0x01,  ///< 覆盖限制
    FUEL_LIMIT_TEMPORARY    = 0x02   ///< 临时限制
};

// ============================================================
// 报警 ID 定义 (can_protocol.h 中未定义)
// ============================================================
enum AlarmId : uint16_t {
    ALARM_ID_OVERSPEED          = 0x0001,  ///< 超速
    ALARM_ID_LOW_OIL_PRESSURE   = 0x0002,  ///< 滑油压力低
    ALARM_ID_HIGH_TEMPERATURE   = 0x0003,  ///< 温度过高
    ALARM_ID_START_FAILURE      = 0x0004,  ///< 起动失败
    ALARM_ID_REVERSE_FAILURE    = 0x0005,  ///< 换向失败
    ALARM_ID_COMMUNICATION_LOSS = 0x0006   ///< 通信中断
};

// ============================================================
// 系统状态标志位（共享定义）
// ============================================================
struct SystemFlags {
    bool engineReady : 1;       ///< 主机准备就绪
    bool systemReady : 1;       ///< 系统准备就绪
    bool atSea : 1;             ///< 航行状态
    bool emergencyStop : 1;     ///< 紧急停车激活
    bool slowDownActive : 1;    ///< 自动降速激活
    bool shutDownActive : 1;    ///< 自动停车激活
    bool startLocked : 1;       ///< 起动闭锁
    bool wrongWay : 1;          ///< 错向报警
};

inline SystemFlags createEmptySystemFlags() {
    SystemFlags f;
    f.engineReady = false;
    f.systemReady = false;
    f.atSea = false;
    f.emergencyStop = false;
    f.slowDownActive = false;
    f.shutDownActive = false;
    f.startLocked = false;
    f.wrongWay = false;
    return f;
}

#endif // ACC20_ENUMS_H