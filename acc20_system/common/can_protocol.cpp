#include "can_protocol.h"

// ============================================================
// ACC20 CAN 协议工具函数实现
// ============================================================

/// 节点 ID 转名称 (英文缩写)
QString dpuNodeName(DpuNodeId id)
{
    switch (id) {
    case NODE_BROADCAST: return QStringLiteral("BROADCAST");
    case NODE_ESU:       return QStringLiteral("ESU");
    case NODE_RPMU1:     return QStringLiteral("RPMU-1");
    case NODE_RPMU2:     return QStringLiteral("RPMU-2");
    case NODE_DGU:       return QStringLiteral("DGU");
    case NODE_MEI:       return QStringLiteral("MEI");
    case NODE_LTU:       return QStringLiteral("LTU");
    case NODE_LTU2:      return QStringLiteral("LTU-2");
    case NODE_PBT:       return QStringLiteral("PBT");
    case NODE_MPP:       return QStringLiteral("MPP");
    case NODE_ACP:       return QStringLiteral("ACP");
    case NODE_BWU:       return QStringLiteral("BWU");
    case NODE_LCP:       return QStringLiteral("LCP");
    default:             return QStringLiteral("UNKNOWN");
    }
}

bool isKnownDpuNode(DpuNodeId id, bool allowBroadcast)
{
    const int value = static_cast<int>(id);
    if (allowBroadcast && id == NODE_BROADCAST) {
        return true;
    }
    return value >= static_cast<int>(NODE_ESU)
        && value <= static_cast<int>(NODE_LCP);
}

/// 节点 ID 转描述 (英文全称)
QString dpuNodeDescription(DpuNodeId id)
{
    switch (id) {
    case NODE_BROADCAST: return QStringLiteral("Broadcast Address");
    case NODE_ESU:       return QStringLiteral("Engine Safety Unit");
    case NODE_RPMU1:     return QStringLiteral("RPM Detector Unit 1");
    case NODE_RPMU2:     return QStringLiteral("RPM Detector Unit 2 (Redundant)");
    case NODE_DGU:       return QStringLiteral("Digital Governor Unit");
    case NODE_MEI:       return QStringLiteral("Main Engine Interface Unit");
    case NODE_LTU:       return QStringLiteral("Lever Telegraph Unit");
    case NODE_LTU2:      return QStringLiteral("LTU (Redundant/Wing)");
    case NODE_PBT:       return QStringLiteral("Pushbutton Telegraph");
    case NODE_MPP:       return QStringLiteral("Multi-Purpose Panel");
    case NODE_ACP:       return QStringLiteral("AutoChief Control Panel");
    case NODE_BWU:       return QStringLiteral("Bridge Wing Unit");
    case NODE_LCP:       return QStringLiteral("Local Control Panel");
    default:             return QStringLiteral("Unknown Node");
    }
}

/// 节点状态转字符串
QString dpuStateString(DpuNodeState s)
{
    switch (s) {
    case DPU_NOT_READY: return QStringLiteral("Not Ready");
    case DPU_READY:     return QStringLiteral("Ready");
    case DPU_ACTIVE:    return QStringLiteral("Active");
    case DPU_FAULT:     return QStringLiteral("Fault");
    case DPU_OFFLINE:   return QStringLiteral("Offline");
    default:            return QStringLiteral("Unknown");
    }
}

/// CAN 总线状态转字符串
QString canBusStateString(CanBusState s)
{
    switch (s) {
    case CAN_BUS_ACTIVE:     return QStringLiteral("Active");
    case CAN_BUS_HOT_BACKUP: return QStringLiteral("Hot Back-up");
    case CAN_BUS_FAULT:      return QStringLiteral("Fault");
    case CAN_BUS_OFFLINE:    return QStringLiteral("Offline");
    default:                 return QStringLiteral("Unknown");
    }
}

/// 挡位对应的标称转速 (rpm)
/// 对标 AC C20 单手柄复合车钟 11 挡位
int gearNominalRpm(TelegraphGear g)
{
    static const int table[] = {
        120, 96, 72, 48, 24, 0, -24, -48, -72, -96, -120
    };
    int idx = static_cast<int>(g);
    if (idx >= 0 && idx < 11)
        return table[idx];
    return 0;
}

/// 挡位方向 (1=正车, 0=停车, -1=倒车)
int gearDirection(TelegraphGear g)
{
    if (g <= TG_DEAD_SLOW_AHEAD)  return 1;   // 正车 (0~4)
    if (g == TG_STOP)             return 0;    // 停车 (5)
    return -1;                                     // 倒车 (6~10)
}

/// 挡位名称 (中文)
QString gearNameCN(TelegraphGear g)
{
    switch (g) {
    case TG_NAV_FULL:         return QStringLiteral("海上全速");
    case TG_FULL_AHEAD:       return QStringLiteral("全速");
    case TG_HALF_AHEAD:       return QStringLiteral("半速");
    case TG_SLOW_AHEAD:       return QStringLiteral("慢速");
    case TG_DEAD_SLOW_AHEAD:  return QStringLiteral("微速");
    case TG_STOP:             return QStringLiteral("停车");
    case TG_DEAD_SLOW_ASTERN: return QStringLiteral("微速");
    case TG_SLOW_ASTERN:      return QStringLiteral("慢速");
    case TG_HALF_ASTERN:      return QStringLiteral("半速");
    case TG_FULL_ASTERN:      return QStringLiteral("全速");
    case TG_EMERG_ASTERN:     return QStringLiteral("应急倒车");
    }
    return QStringLiteral("未知");
}

/// 挡位名称 (英文缩写, 对标 AC C20 面板)
QString gearNameShort(TelegraphGear g)
{
    switch (g) {
    case TG_NAV_FULL:         return QStringLiteral("N.Full");
    case TG_FULL_AHEAD:       return QStringLiteral("Full");
    case TG_HALF_AHEAD:       return QStringLiteral("Half");
    case TG_SLOW_AHEAD:       return QStringLiteral("Slow");
    case TG_DEAD_SLOW_AHEAD:  return QStringLiteral("D.Slow");
    case TG_STOP:             return QStringLiteral("Stop");
    case TG_DEAD_SLOW_ASTERN: return QStringLiteral("D.Slow");
    case TG_SLOW_ASTERN:      return QStringLiteral("Slow");
    case TG_HALF_ASTERN:      return QStringLiteral("Half");
    case TG_FULL_ASTERN:      return QStringLiteral("Full");
    case TG_EMERG_ASTERN:     return QStringLiteral("E.Astern");
    }
    return QStringLiteral("---");
}

/// 连续值 → 挡位映射（带滞回）
TelegraphGear valueToGear(int value, TelegraphGear prevGear, int hysteresis)
{
    const int centers[] = {120, 96, 72, 48, 24, 0, -24, -48, -72, -96, -120};
    const int N = 11;

    int pi = static_cast<int>(prevGear);
    if (pi >= 0 && pi < N) {
        if (value >= centers[pi] - hysteresis && value <= centers[pi] + hysteresis) {
            return prevGear;
        }
    }

    int bestIdx = 0;
    int bestDist = 10000;
    for (int i = 0; i < N; ++i) {
        int d = qAbs(value - centers[i]);
        if (d < bestDist) { bestDist = d; bestIdx = i; }
    }
    return static_cast<TelegraphGear>(bestIdx);
}
