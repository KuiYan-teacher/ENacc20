# ACC20分布式主机遥控系统技术设计文档

> **文档版本**: V1.0
> **日期**: 2026-06-12
> **适用范围**: ACC20 (AutoChief C20) 分布式主机遥控系统软硬件实施

---

## 第一章 系统基本概述

### 1.1 系统背景

ACC20 是一套仿照 Kongsberg AutoChief C20 系统的船舶主机遥控系统，采用分布式处理单元（DPU, Distributed Processing Unit）架构。系统通过双冗余 CAN 2.0B 总线（250Kbps）连接各功能节点，实现以下核心功能：

- **主机起停控制**：完整的起动/停车/换向状态机，含起动保护逻辑
- **车钟指令传输**：11 挡车钟指令的采集、传输与执行
- **PID 转速调节**：数字调速器实现闭环转速控制
- **安全保护**：独立安全单元（ESU）实现 6 项安全参数监测
- **控制权切换**：三级控制位置（机旁/集控室/驾驶台）管理
- **报警管理**：四级报警体系，含可取消窗口机制

**技术栈**：

| 项目 | 选型 |
|------|------|
| 编程语言 | C++17 |
| GUI 框架 | Qt 5.15.13 |
| 构建系统 | qmake |
| CAN 通信 | Qt SerialBus (QCanBusDevice) |
| 配置管理 | QSettings (INI 格式) |
| 目标平台 | ARM 嵌入式 Linux |
| 开发调试 | WSL (Windows Subsystem for Linux) + Windows 桩模式 |

### 1.2 系统设计目标

| 设计目标 | 实现方式 |
|---------|---------|
| **高可靠性** | 双冗余 CAN 总线热备份，自动故障切换，帧去重机制 |
| **模块化** | 标准化 DPU 模块，每个节点独立运行，继承统一基类 DpuBase |
| **安全性** | ESU 独立安全保护，不受主控系统故障影响 |
| **灵活性** | 软件组态（INI 配置文件）适配不同船舶和主机类型 |
| **可维护性** | 条件编译支持无硬件开发模式（Windows 桩模式） |
| **实时性** | 心跳 100ms、车钟数据 50ms、PID 控制 50ms 周期 |

### 1.3 系统应用范围

ACC20 系统适用于以下主机类型：

1. **定距桨可逆转主机**：通过正倒车换向实现前进/后退
2. **可调螺距桨不可逆转主机**：通过螺距调节实现前进/后退
3. **MAN B&W ME 系列智能型电喷主机**：支持电子控制燃油喷射
4. **SULZER RT-flex 系列智能型电喷主机**：支持共轨燃油系统

---

## 第二章 系统组成架构

### 2.1 物理安装位置与设备组成

| 安装位置 | 组成单元 | 英文缩写 | 说明 |
|---------|---------|---------|------|
| 驾驶台 | BMU (Bridge Manoeuvring Unit) | BMU | ACP 控制面板 + LTU 单手柄复合车钟 |
| 驾驶台 | OPU (Order Printer Unit) | OPU | 车令打印机（RS485/Modbus RTU） |
| 驾驶台 | BWU (Bridge Wing Unit) | BWU | 侧翼操作单元（可选，NODE_BWU=0x0B） |
| 集控室 | CMU (Control Room Manoeuvring Unit) | CMU | ACP + LTU（与驾驶台结构类似） |
| 集控室 | IPU (Indication Panel Unit) | IPU | 指示面板 |
| 机舱 | MEI (Main Engine Interface) | MEI | 主机接口单元，执行起动/停车/换向 |
| 机舱 | ESU (Engine Safety Unit) | ESU | 主机安全单元，独立安全保护 |
| 机舱 | DGU/DGS (Digital Governor Unit) | DGU | 数字调速单元，PID 闭环转速控制 |
| 机舱 | RPMD (RPM Detector) | RPMD | 转速检测箱（含 RPME1 + RPME2 双冗余） |
| 机舱 | LCP (Local Control Panel) + PBT | LCP | 机旁控制面板 + 按钮式车钟 |

### 2.2 DPU 模块总览

系统共包含 8 个 DPU 模块，每个模块对应一个独立的可执行程序：

| 子目录 | 节点 ID | 名称 | 用途 | 有 GUI | 可执行文件 |
|--------|--------|------|------|-------|-----------|
| dpu_bridge | 0x0A | ACP | 驾驶台核心控制面板，系统"大脑" | 是 | DpuBridge |
| dpu_ecr | 0x09 | MPP/PBT | 集控室按钮式车钟操作 | 是 | DpuEcr |
| dpu_local | 0x05 | Local | 机旁直接控制，最高优先级 | 是 | DpuLocal |
| dpu_ltu | 0x06/0x07 | LTU | 手柄位置采集、11 挡转换 | 否 | DpuLtu |
| dpu_dgu | 0x04 | DGU | PID 转速闭环控制 | 否 | DpuDgu |
| dpu_mei | 0x05 | MEI | 起动/停车/换向执行 | 否 | DpuMei |
| dpu_esu | 0x01 | ESU | 安全保护，独立运行 | 否 | DpuEsu |
| dpu_rpmu | 0x02/0x03 | RPMU | 转速检测，双冗余 | 否 | DpuRpmu |

### 2.3 公共库 (common/) 架构

公共库为所有 DPU 模块提供统一的通信协议、基类和配置管理：

```
common/
├── can_protocol.h    -- CAN 协议核心定义（结构体、枚举、工具函数）
├── can_protocol.cpp  -- CAN 协议工具函数实现
├── can_interface.h   -- 双冗余 CAN 通信接口
├── can_interface.cpp -- CAN 通信接口实现
├── dpu_base.h        -- DPU 抽象基类
├── dpu_base.cpp      -- DPU 基类实现
├── app_config.h      -- 通用配置管理
├── app_config.cpp    -- 配置管理实现
├── canbus_stub.h     -- CAN 硬件桩（Windows 开发模式）
└── src/core/
    └── enums.h       -- 公共枚举定义
```

**各文件职责说明**：

| 文件 | 职责 |
|------|------|
| `can_protocol.h` | 定义所有 CAN 消息结构体、节点 ID 枚举、功能类型枚举、车钟挡位枚举、报警类型枚举、命令类型枚举、工具函数 |
| `can_interface.h` | 封装双冗余 CAN 通信，管理 CAN0/CAN1 通道，实现心跳发送、帧去重、自动故障切换 |
| `dpu_base.h` | 所有 DPU 节点的抽象基类，提供统一的初始化接口、心跳管理、状态上报、CAN 收发接口 |
| `app_config.h` | 基于 QSettings 的通用配置管理，支持 INI 格式配置文件读写 |
| `canbus_stub.h` | Windows 开发模式下的 CAN 硬件桩实现，提供模拟数据 |

---

## 第三章 系统功能详述

### 3.1 逻辑控制功能

#### 3.1.1 起动闭锁

主机在以下条件下禁止起动：

| 序号 | 闭锁条件 | 检测来源 |
|------|---------|---------|
| 1 | 主机故障停车（SHUT_DOWN 激活） | ESU |
| 2 | 起动空气压力低（< 15 bar） | MEI 传感器 |
| 3 | 转速检测故障（RPMU 离线） | ACP 心跳检测 |
| 4 | 调速器脱开（DGU 离线） | ACP 心跳检测 |
| 5 | 盘车机未脱开 | MEI 传感器 |
| 6 | 滑油压力低（< 2.0 bar） | MEI 传感器 |
| 7 | 超速保护激活 | ESU |
| 8 | 连续起动次数超限（>= 3 次） | MEI EngineLogic |

#### 3.1.2 起动功能

| 起动类型 | 说明 |
|---------|------|
| **正常起动** | 车钟从 STOP 推至正车/倒车挡位，MEI 检查条件后打开起动电磁阀 |
| **慢转起动** | 主机停机超过规定时间后的首次起动，先慢转 2~3 圈再正式起动 |
| **重复起动** | 首次起动失败后自动重试，最多 3 次，间隔可配置 |
| **重起动** | 特殊模式下增加起动空气压力/延长起动时间 |
| **起动失败报警** | 超过最大起动次数或起动超时（30 秒）后触发报警 |

**起动保护参数**（来自 `mei_config.ini`）：

| 参数 | 默认值 | 说明 |
|------|--------|------|
| StartTimeout | 30 秒 | 单次起动超时 |
| MaxStartAttempts | 3 次 | 最大连续起动次数 |
| StartAirPressureThreshold | 15 bar | 起动空气压力阈值 |
| RunningRpmThreshold | 20 rpm | 判定主机运转的转速阈值 |

**起动失败原因枚举** (`StartFailReason`)：

| 值 | 名称 | 说明 |
|----|------|------|
| 0 | START_FAIL_NONE | 无失败 |
| 1 | START_FAIL_LOW_AIR | 起动空气压力不足 |
| 2 | START_FAIL_TURNING_GEAR | 盘车机未脱开 |
| 3 | START_FAIL_LOW_LUBE_OIL | 滑油压力低 |
| 4 | START_FAIL_TIMEOUT | 起动超时 |
| 5 | START_FAIL_MAX_ATTEMPTS | 超过最大起动次数 |
| 6 | START_FAIL_OVERSPEED | 超速保护 |

#### 3.1.3 换向功能

| 换向类型 | 说明 |
|---------|------|
| **停车换向** | 主机停车后，换向阀动作改变燃油凸轮位置，再起动 |
| **运行中换向** | 主机运转中直接换向（先减速 -> 停油 -> 换向 -> 制动 -> 反向起动） |
| **应急倒车** | 紧急情况下的快速倒车操作，跳过部分正常流程 |

**换向状态机**：

```
AHEAD <--> REVERSING <--> ASTERN
```

换向超时保护：默认 15 秒（`ReversingTimeout`）。

#### 3.1.4 停车功能

| 停车类型 | 说明 |
|---------|------|
| **正常停车** | 车钟推至 STOP，MEI 关闭燃油泵（断油），主机自然减速停车 |
| **紧急停车** | 立即断油 + 关闭所有执行机构，最高优先级，任何控制位置均可触发 |

#### 3.1.5 辅助功能

| 功能 | 说明 |
|------|------|
| **辅助风机控制** | 起动前/运转中控制辅助风机运行 |
| **燃油凸轮监控** | 监控换向过程燃油凸轮位置是否到位 |

### 3.2 转速控制功能

#### 3.2.1 11 挡车钟

系统采用单手柄复合车钟，共 11 个挡位：

| 挡位枚举 | 挡位值 | 中文名称 | 英文名称 | 标称转速 (rpm) |
|---------|--------|---------|---------|---------------|
| TG_NAV_FULL | 0 | 海上全速 | Navigation Full | +120 |
| TG_FULL_AHEAD | 1 | 全速 | Full Ahead | +96 |
| TG_HALF_AHEAD | 2 | 半速 | Half Ahead | +72 |
| TG_SLOW_AHEAD | 3 | 慢速 | Slow Ahead | +48 |
| TG_DEAD_SLOW_AHEAD | 4 | 微速 | Dead Slow Ahead | +24 |
| TG_STOP | 5 | 停车 | Stop | 0 |
| TG_DEAD_SLOW_ASTERN | 6 | 微速倒车 | Dead Slow Astern | -24 |
| TG_SLOW_ASTERN | 7 | 慢速倒车 | Slow Astern | -48 |
| TG_HALF_ASTERN | 8 | 半速倒车 | Half Astern | -72 |
| TG_FULL_ASTERN | 9 | 全速倒车 | Full Astern | -96 |
| TG_EMERG_ASTERN | 10 | 应急倒车 | Emergency Astern | -120 |

#### 3.2.2 PID 闭环转速控制

DGU（数字调速单元）采用标准位置式 PID 控制器实现转速闭环控制：

```
              +-------+         +-------+         +--------+
设定转速 --->|  PID  |--燃油指数-->| 燃油  |--油门-->| 主机   |
              | 控制器 |         | 执行器 |         |        |
实际转速 <---|       |<--反馈---|       |<--转速---|        |
              +-------+         +-------+         +--------+
```

**PID 参数**（默认值）：

| 参数 | 默认值 | 说明 |
|------|--------|------|
| Kp | 1.5 | 比例增益 |
| Ki | 0.05 | 积分增益 |
| Kd | 0.1 | 微分增益 |
| OutputMin | 0 | 输出下限（%） |
| OutputMax | 100 | 输出上限（%） |
| SampleTime | 50 ms | 采样周期 |
| IntegralLimit | 50 | 积分限幅（anti-windup） |
| DerivativeFilterAlpha | 0.1 | 微分滤波系数 |

#### 3.2.3 临界转速回避

主机在 40~60 rpm 范围内为临界转速区，PID 控制器需自动回避：

- 设定转速从低到高通过临界区时：转速快速跃升至 60 rpm 以上
- 设定转速从高到低通过临界区时：转速快速降至 40 rpm 以下
- 临界区参数可通过配置文件调整（`CriticalRpmLow=40`, `CriticalRpmHigh=60`）

#### 3.2.4 加速速率限制

车钟从低挡位推至高挡位时，转速不能立即到达目标值，需按设定速率逐步增加，防止主机热负荷突变。

#### 3.2.5 负荷程序控制

在加速过程中，根据增压空气压力、排气温度等参数对燃油供给进行程序化限制，确保主机在安全负荷范围内加速。

### 3.3 转速与负荷限制

| 限制类型 | 限制值 | 说明 |
|---------|--------|------|
| **增压空气压力限制** | 根据扫气压力动态计算 | 防止增压空气不足时过度喷油 |
| **轮机长最大转速限制** | 110 rpm | 由轮机长设定，防止超负荷运行 |
| **手动限制** | 100 rpm | 操作员手动设定的临时限制 |
| **故障降速限制** | 90 rpm | 安全参数触发 SLOW_DOWN 时自动降至此转速 |
| **临界转速回避** | 40~60 rpm | 自动跳过临界转速区 |
| **系统最大转速** | 120 rpm | 转速设定值上限 |

### 3.4 安全保护功能

ESU（主机安全单元）独立监测 6 项安全参数，详见 5.7 节。

### 3.5 控制权管理

#### 3.5.1 三级控制位置

| 控制位置 | 枚举值 | 优先级 | 说明 |
|---------|--------|--------|------|
| 机旁 (LOCAL) | CONTROL_LOCAL = 0 | 最高 | LCP 直接控制，可强制取得 |
| 集控室 (ECR) | CONTROL_ECR = 1 | 中等 | 集控室按钮式车钟操作 |
| 驾驶台 (BRIDGE) | CONTROL_BRIDGE = 2 | 最低 | 驾驶台手柄车钟操作 |

#### 3.5.2 控制权切换流程

```
请求方                              目标方
  |                                   |
  |--- CAN_FUNC_TRANSFER_REQ (请求)--->|
  |                                   |
  |<-- CAN_FUNC_TRANSFER_REQ (确认)----|   (操作员在目标方确认)
  |                                   |
  |======= 控制权切换完成 =========|
  |                                   |
  |     (超时 5 秒未确认则切换失败)    |
```

- **机旁控制**：可强制取得控制权（`forceSwitch`），无需目标方确认
- **集控室/驾驶台切换**：需要请求 + 确认流程，5 秒超时保护

#### 3.5.3 辅车钟

| 辅车钟状态 | 枚举值 | 说明 |
|-----------|--------|------|
| 完车 (FWE) | AUX_FWE = 0 | Finished With Engine，主机维护状态 |
| 备车 (SBE) | AUX_SBE = 1 | Stand By Engine，准备起航 |
| 定速航行 (NAV) | AUX_NAV = 2 | At Sea / Navigation，正常航行 |

### 3.6 报警管理

#### 3.6.1 四级报警体系

| 报警级别 | 枚举值 | 说明 | 典型动作 |
|---------|--------|------|---------|
| NONE | ALARM_NONE = 0 | 无报警 | -- |
| WARNING | ALARM_WARNING = 1 | 警告（普通报警） | 声光提示 |
| SLOW_DOWN | ALARM_SLOW_DOWN = 2 | 故障降速 | 自动降速至 90 rpm |
| SHUT_DOWN | ALARM_SHUT_DOWN = 3 | 故障停车 | 自动停车 |

#### 3.6.2 报警取消机制

- SLOW_DOWN 和 SHUT_DOWN 报警触发后有 **30 秒可取消窗口**
- 在窗口期内，操作员可通过按钮取消降速/停车指令
- 超过 30 秒后报警不可取消，自动执行降速/停车
- 取消窗口时间可通过配置文件调整（`SlowDownCancelWindow`, `ShutDownCancelWindow`）

#### 3.6.3 报警状态机

```
INACTIVE --> PENDING --> ACTIVE --> ACKNOWLEDGED --> INACTIVE
   ^           |           |                          ^
   |           |           |                          |
   +-----------+-----------+--------------------------+
           (参数恢复正常)
```

| 状态 | 枚举值 | 说明 |
|------|--------|------|
| ALARM_INACTIVE | 0 | 未激活 |
| ALARM_PENDING | 1 | 延时确认中（参数超限但未超过延时） |
| ALARM_ACTIVE | 2 | 已激活（已确认超限） |
| ALARM_ACKNOWLEDGED | 3 | 已确认（操作员已确认报警） |

---

## 第四章 基于CAN总线的分布式设计实现

### 4.1 双冗余 CAN 总线架构

#### 4.1.1 总线规格

| 参数 | 值 |
|------|-----|
| CAN 版本 | CAN 2.0B |
| 帧格式 | 29-bit 扩展帧 |
| 波特率 | 250 Kbps |
| 数据长度 | 固定 8 字节 |
| 主总线 | CAN0 |
| 冗余总线 | CAN1 |

#### 4.1.2 冗余机制

- CAN0（主总线）和 CAN1（冗余总线）**同时发送**所有帧
- 接收端优先使用主总线数据，冗余总线作为备份
- 自动故障切换：当主总线故障时自动切换到冗余总线
- **帧去重机制**：5 ms 时间窗口内相同 CAN ID 的帧只处理一次，防止双路重复接收

#### 4.1.3 CanInterface 类核心设计

```cpp
class CanInterface : public QObject {
    // 核心方法
    bool initialize(const QString &can0Name, const QString &can1Name, int baudRate = 250000);
    void sendFrame(const CanFrame &frame);           // 双路同时发送
    void processIncomingFrame(const CanFrame &frame, int channel); // 帧处理+去重
    void startHeartbeat();                            // 启动心跳
    bool isConnected() const;                          // 至少一个通道正常
    bool isRedundantHealthy() const;                   // 双通道均正常
    int activeChannel() const;                         // 当前活动通道

    // 关键常量
    static constexpr int HEARTBEAT_INTERVAL_MS = 100;  // 心跳发送间隔
    static constexpr int HEARTBEAT_TIMEOUT_MS  = 300;  // 心跳超时阈值
    static constexpr int FRAME_DEDUP_MS       = 5;    // 帧去重时间窗口
};
```

### 4.2 CAN ID 编码方案 (29-bit)

```
 28   27   26   25   24   23   22   21   20   19   18   17   16   15   14   13   12   11   10   9    8    7    6    5    4    3    2    1    0
+----+----+----+----+----+----+----+----+----+----+----+----+----+----+----+----+----+----+----+----+----+----+----+----+----+----+----+----+----+----+
|          功能类型 (8-bit)            |           源节点 (8-bit)           |           目标节点 (8-bit)           |     子类型 (5-bit)     |
+----+----+----+----+----+----+----+----+----+----+----+----+----+----+----+----+----+----+----+----+----+----+----+----+----+----+----+----+----+----+
  bits 28-21                           bits 20-13                           bits 12-5                            bits 4-0
```

**CAN ID 构造函数**：

```cpp
static uint32_t makeCanId(CanFunctionType func, DpuNodeId src, DpuNodeId dst, uint8_t sub = 0) {
    return (static_cast<uint32_t>(func) << 21)
         | (static_cast<uint32_t>(src)  << 13)
         | (static_cast<uint32_t>(dst)  << 5)
         | (static_cast<uint32_t>(sub)  & 0x1F);
}
```

### 4.3 CAN 功能类型定义

| 功能码 | 名称 | 数据流向 | 说明 |
|--------|------|---------|------|
| 0x10 | RPM_DATA | RPMU -> ACP/DGU | 转速数据 |
| 0x20 | PRESSURE_DATA | MEI -> ACP | 压力/模拟量数据 |
| 0x21 | FUEL_DATA | DGU -> ACP | 燃油指数数据 |
| 0x30 | STATUS_DATA | 各 DPU -> 广播 | 节点状态数据 |
| 0x40 | ALARM_DATA | ESU/MEI -> ACP | 报警数据 |
| 0x50 | COMMAND | ACP -> 各 DPU | 控制命令 |
| 0x60 | HEARTBEAT | 各 DPU -> 广播 | 心跳报文 |
| 0x70 | TRANSFER_REQ | 双向 | 控制权切换请求 |
| 0x80 | TELEGRAPH | LTU -> ACP | 车钟数据 |
| 0x90 | ENGINE_CMD | ACP -> MEI/ESU | 主机控制命令 |

### 4.4 CAN 消息结构体

所有消息均为 8 字节，使用 `#pragma pack(1)` 保证内存对齐。

#### 4.4.1 CanMsgRpm -- 转速数据

```
来源: RPMU1/RPMU2  目标: ACP, DGU  功能码: 0x10
```

| 字段 | 类型 | 字节偏移 | 说明 |
|------|------|---------|------|
| currentRpm | int16_t | 0-1 | 实际转速 (-120 ~ +120 rpm) |
| setpointRpm | int16_t | 2-3 | 设定转速 |
| direction | uint8_t | 4 | 0=停车, 1=正车, 2=倒车 |
| status | uint8_t | 5 | 0=无效, 1=有效 |
| reserved | uint8_t[2] | 6-7 | 保留 |

#### 4.4.2 CanMsgPressure -- 压力/模拟量数据

```
来源: MEI  目标: ACP  功能码: 0x20
```

| 字段 | 类型 | 字节偏移 | 说明 |
|------|------|---------|------|
| startAirPressure | int16_t | 0-1 | 起动空气压力 (0~40 bar, 精度 0.1) |
| scavengePressure | int16_t | 2-3 | 扫气压力 (备用) |
| status | uint8_t | 4 | 传感器状态 |
| reserved | uint8_t[3] | 5-7 | 保留 |

#### 4.4.3 CanMsgFuel -- 燃油指数数据

```
来源: DGU  目标: ACP  功能码: 0x21
```

| 字段 | 类型 | 字节偏移 | 说明 |
|------|------|---------|------|
| fuelIndex | int16_t | 0-1 | 燃油指数 (0~100%) |
| fuelRack | int16_t | 2-3 | 油门齿条位置 (备用) |
| fuelLimitActive | uint8_t | 4 | 燃油限制激活标志 |
| reserved | uint8_t[3] | 5-7 | 保留 |

#### 4.4.4 CanMsgStatus -- 节点状态数据

```
来源: 各 DPU  目标: 广播  功能码: 0x30
```

| 字段 | 类型 | 字节偏移 | 说明 |
|------|------|---------|------|
| nodeState | uint8_t | 0 | 节点状态 (DpuNodeState) |
| canAState | uint8_t | 1 | CAN A 总线状态 (CanBusState) |
| canBState | uint8_t | 2 | CAN B 总线状态 (CanBusState) |
| firmwareMajor | uint8_t | 3 | 固件主版本号 |
| firmwareMinor | uint8_t | 4 | 固件次版本号 |
| reserved | uint8_t[3] | 5-7 | 保留 |

#### 4.4.5 CanMsgAlarm -- 报警数据

```
来源: ESU/MEI  目标: ACP  功能码: 0x40
```

| 字段 | 类型 | 字节偏移 | 说明 |
|------|------|---------|------|
| alarmId | uint16_t | 0-1 | 报警 ID |
| alarmType | uint8_t | 2 | 报警类型 (AlarmType: 0=无, 1=警告, 2=降速, 3=停车) |
| alarmState | uint8_t | 3 | 0=未激活, 1=激活, 2=已确认 |
| cancellable | uint8_t | 4 | 0=不可取消, 1=可取消 |
| reserved | uint8_t[3] | 5-7 | 保留 |

#### 4.4.6 CanMsgHeartbeat -- 心跳报文

```
来源: 各 DPU  目标: 广播  功能码: 0x60
```

| 字段 | 类型 | 字节偏移 | 说明 |
|------|------|---------|------|
| nodeId | uint8_t | 0 | 发送节点 ID |
| canAStatus | uint8_t | 1 | CAN A 状态 |
| canBStatus | uint8_t | 2 | CAN B 状态 |
| uptime | uint8_t | 3 | 运行时间 (单位: 100ms, 循环 0~25) |
| reserved | uint8_t[4] | 4-7 | 保留 |

#### 4.4.7 CanMsgTelegraph -- 车钟数据

```
来源: LTU  目标: ACP, 其他 LTU  功能码: 0x80
```

| 字段 | 类型 | 字节偏移 | 说明 |
|------|------|---------|------|
| leverPosition | int16_t | 0-1 | 手柄位置 (-120 ~ +120) |
| gear | uint8_t | 2 | 挡位 (TelegraphGear, 0~10) |
| auxState | uint8_t | 3 | 辅车钟状态 (AuxTelegraphState) |
| inCommand | uint8_t | 4 | 0=否, 1=该 LTU 具有控制权 |
| reserved | uint8_t[3] | 5-7 | 保留 |

#### 4.4.8 CanMsgTransferReq -- 控制权切换请求

```
双向: 请求方 <-> 目标节点  功能码: 0x70
```

| 字段 | 类型 | 字节偏移 | 说明 |
|------|------|---------|------|
| fromPosition | uint8_t | 0 | 当前控制位置 (ControlPosition) |
| toPosition | uint8_t | 1 | 目标控制位置 (ControlPosition) |
| requestType | uint8_t | 2 | 0=请求, 1=确认, 2=拒绝 |
| reserved | uint8_t[5] | 3-7 | 保留 |

#### 4.4.9 CanMsgEngineCmd -- 主机控制命令

```
来源: ACP  目标: MEI/ESU  功能码: 0x90
```

| 字段 | 类型 | 字节偏移 | 说明 |
|------|------|---------|------|
| commandType | uint8_t | 0 | 命令类型 (EngineCommandType) |
| targetRpm | int16_t | 1-2 | 目标转速 (仅 CMD_SET_RPM) |
| targetDirection | uint8_t | 3 | 目标方向 (仅 CMD_REVERSE) |
| param1 | uint8_t | 4 | 附加参数 1 |
| param2 | uint8_t | 5 | 附加参数 2 |
| reserved | uint8_t[3] | 6-8 | 保留 |

**EngineCommandType 枚举**：

| 值 | 名称 | 说明 |
|----|------|------|
| 1 | CMD_START | 起动主机 |
| 2 | CMD_STOP | 停止主机 |
| 3 | CMD_REVERSE | 换向 |
| 4 | CMD_SET_RPM | 设定转速 |
| 5 | CMD_ESTOP | 紧急停车 |
| 6 | CMD_CANCEL_SLOWDOWN | 取消降速 |
| 7 | CMD_CANCEL_SHUTDOWN | 取消停车 |

### 4.5 心跳与故障检测

#### 4.5.1 心跳参数

| 参数 | 值 | 说明 |
|------|-----|------|
| 发送间隔 | 100 ms | 每个节点周期性广播心跳 |
| 超时阈值 | 300 ms | 连续 3 个周期未收到心跳则判定离线 |
| 帧去重窗口 | 5 ms | 防止双路重复接收 |

#### 4.5.2 节点状态转换

```
  NOT_READY ----(初始化完成)----> READY ----(收到首个心跳/开始工作)----> ACTIVE
      ^                                                                            |
      |                                                                            v
   (复位)                                                                     FAULT/OFFLINE
      |                                                                            |
      +<-----------------------(故障恢复)-----------------------------------------+
```

| 状态 | 枚举值 | 说明 |
|------|--------|------|
| DPU_NOT_READY | 0 | 未就绪（刚上电/初始化中） |
| DPU_READY | 1 | 就绪（初始化完成，等待工作） |
| DPU_ACTIVE | 2 | 激活/工作中 |
| DPU_FAULT | 3 | 故障 |
| DPU_OFFLINE | 4 | 离线（心跳超时） |

#### 4.5.3 CAN 总线状态

| 状态 | 枚举值 | 说明 |
|------|--------|------|
| CAN_BUS_ACTIVE | 0 | 正常工作 |
| CAN_BUS_HOT_BACKUP | 1 | 热备份 |
| CAN_BUS_FAULT | 2 | 故障 |
| CAN_BUS_OFFLINE | 3 | 离线 |

### 4.6 系统拓扑图

```
                         +---------------------------+
                         |        驾驶台 (Bridge)       |
                         |                           |
                         |  +-------+    +--------+  |
                         |  |  ACP  |<-->|  LTU   |  |
                         |  |(0x0A) |    | (0x06) |  |
                         |  +---+---+    +--------+  |
                         |      |                      |
                         |  +-------+                 |
                         |  | OPU   |                 |
                         |  |(打印机)|                 |
                         |  +-------+                 |
                         +------|----------------------+
                                |
                    ============|====================  CAN0 (主总线)
                    ============|====================  CAN1 (冗余总线)
                                |
                         +------|----------------------+
                         |      |    集控室 (ECR)       |
                         |  +---+---+                  |
                         |  |  MPP  |                  |
                         |  |(0x09) |                  |
                         |  +-------+                  |
                         +------|----------------------+
                                |
                    ============|====================  CAN0 (主总线)
                    ============|====================  CAN1 (冗余总线)
                                |
                         +------|----------------------+
                         |      |      机舱 (Engine     |
                         |      |       Room)           |
                         |      |                      |
                         |  +---+--------+              |
                         |  |    MEI     |              |
                         |  |   (0x05)   |              |
                         |  +---+--------+              |
                         |      |                      |
                         |  +---+--------+  +--------+  |
                         |  |    ESU     |  |  DGU   |  |
                         |  |   (0x01)   |  | (0x04) |  |
                         |  +------------+  +---+----+  |
                         |                      |       |
                         |  +--------+  +------+  |   |
                         |  | RPMU1  |  | RPMU2 |  |   |
                         |  | (0x02) |  | (0x03)|  |   |
                         |  +--------+  +--------+  |   |
                         |                           |
                         |  +--------+                |
                         |  | Local  |                |
                         |  | (0x05) |                |
                         |  +--------+                |
                         +---------------------------+
```

---

## 第五章 各分布模块功能详述

### 5.1 驾驶台 DPU (dpu_bridge / ACP)

#### 5.1.1 模块概述

- **节点 ID**: NODE_ACP (0x0A)
- **对标**: Kongsberg ACC20 驾驶台 BMU (Bridge Manoeuvring Unit)
- **功能**: 系统核心控制面板，作为分布式系统的"大脑"，协调所有子系统
- **可执行文件**: DpuBridge

#### 5.1.2 核心类 BridgeController

```cpp
class BridgeController : public QObject {
public:
    bool initialize(const QString &configPath = "bridge_config.ini");
    int getNodeId() const;  // 返回 0x0A

    // 子系统访问
    EngineDataModel *dataModel() const;
    ControlPositionManager *controlPosition() const;
    AlarmManager *alarmManager() const;
    BridgeConfig *config() const;

    // 操作接口
    void updateLeverPosition(int pos);       // 更新车钟手柄位置
    void requestControlChange(int target);   // 请求控制权切换
    void emergencyStop();                    // 紧急停车
    void resetEmergencyStop();               // 复位紧急停车
    void acknowledgeAlarms();                // 确认报警
    void cancelSlowdown();                    // 取消降速
    void cancelShutdown();                    // 取消停车

signals:
    void initialized(bool success);
    void commStatusChanged(bool canOk, bool modbusOk);

private:
    EngineDataModel *m_dataModel;            // 主机数据模型
    ControlPositionManager *m_ctrlPos;       // 控制权管理
    AlarmManager *m_alarmMgr;                // 报警管理
    BridgeConfig *m_config;                  // 配置管理
};
```

#### 5.1.3 聚合子系统

| 子系统 | 类名 | 职责 |
|--------|------|------|
| 主机数据模型 | EngineDataModel | 统一管理转速、压力、燃油、控制位置、报警列表等实时数据 |
| 控制权管理 | ControlPositionManager | 三级控制权切换状态机，5 秒超时保护 |
| 报警管理 | AlarmManager | 报警触发/取消/确认，30 秒可取消窗口，蜂鸣器控制 |
| 配置管理 | BridgeConfig | 驾驶台节点配置参数管理 |
| 打印机协议 | PrinterProtocol | 车令打印机 Modbus RTU 协议（RS485，从站地址 0x02） |

#### 5.1.4 UI 页面与自定义控件

| 类型 | 名称 | 文件 | 说明 |
|------|------|------|------|
| 页面 | AcpControlPage | acp_control_page.h/cpp | 控制位置/模式子页面 |
| 页面 | AcpAlarmPage | acp_alarm_page.h/cpp | 报警列表子页面 |
| 页面 | AcpLimiterPage | acp_limiter_page.h/cpp | 转速限制参数子页面 |
| 页面 | AcpMiscPage | acp_misc_page.h/cpp | 辅助功能子页面 |
| 控件 | AccGauge | accgauge.h/cpp | 自定义转速表盘控件 |
| 控件 | SegmentBar | segmentbar.h/cpp | 自定义分段条形指示控件 |
| 控件 | LtuLever | ltulever.h/cpp | 自定义车钟手柄可视化控件 |

#### 5.1.5 打印机协议 (PrinterProtocol)

通过 RS485/Modbus RTU 连接车令打印机，记录以下事件：

| 事件类型 | 枚举值 | 说明 |
|---------|--------|------|
| EVENT_GEAR_CHANGE | 0 | 手柄挡位变化 |
| EVENT_CONTROL_TRANSFER | 1 | 控制权切换 |
| EVENT_AUX_TELEGRAPH | 2 | 副车钟变化 |
| EVENT_EMERGENCY_STOP | 3 | 应急停车 |
| EVENT_EMERGENCY_RESET | 4 | 应急停车复位 |
| EVENT_ALARM_SHD | 5 | SHUT_DOWN 报警 |
| EVENT_ALARM_SLD | 6 | SLOW_DOWN 报警 |
| EVENT_ALARM_CLEAR | 7 | 报警清除 |

### 5.2 集控室 DPU (dpu_ecr)

#### 5.2.1 模块概述

- **节点 ID**: NODE_MPP (0x09)，同时管理 NODE_PBT (0x08) 功能
- **对标**: Kongsberg ACC20 PBT (按钮式车钟) + MPP (多功能面板)
- **可执行文件**: DpuEcr

#### 5.2.2 核心类 EcrController

```cpp
class EcrController : public QObject {
public:
    bool initialize(const QString &configPath = "ecr_config.ini");

    // 子系统访问
    EngineDataModel *dataModel() const;
    ControlPositionManager *controlPosition() const;
    EcrConfig *config() const;

    // 按钮式车钟操作
    void sendTelegraphCommand(TelegraphGear gear);  // 发送挡位命令
    void sendTelegraphRpm(int rpm);                 // 发送转速设定

    // 控制权管理
    void requestControlFromBridge();                 // 从驾驶台获取控制权
    void yieldControlToLocal();                     // 向机旁交出控制权
    void requestControlChange(ControlPosition target);

    // 辅车钟
    void setAuxTelegraph(AuxTelegraphState state);

    // 报警与紧急操作
    void acknowledgeAlarms();
    void cancelSlowdown();
    void cancelShutdown();
    void emergencyStop();
    void resetEmergencyStop();

signals:
    void initialized(bool success);
    void commStatusChanged(bool canOk);
    void telegraphCommandSent(TelegraphGear gear);
    void controlTransferRequested(ControlPosition from, ControlPosition to);
};
```

#### 5.2.3 UI 页面

| 页面 | 文件 | 说明 |
|------|------|------|
| EcrMainPage | ecr_main_page.h/cpp | 主页面（车钟操作、控制权） |
| EcrEnginePage | ecr_engine_page.h/cpp | 主机状态页面 |
| EcrAlarmPage | ecr_alarm_page.h/cpp | 报警列表页面 |

### 5.3 机旁 DPU (dpu_local)

#### 5.3.1 模块概述

- **节点 ID**: NODE_MEI (0x05)（复用 MEI 节点 ID）
- **对标**: Kongsberg ACC20 MEI 节点机旁控制功能
- **特点**: 具有最高控制优先级，可强制取得控制权
- **可执行文件**: DpuLocal

#### 5.3.2 核心类 LocalController

```cpp
class LocalController : public QObject {
public:
    bool initialize(const QString &configPath = "local_config.ini");

    // 子系统访问
    EngineDataModel *dataModel() const;
    LocalConfig *config() const;

    // 控制权管理
    void forceTakeControl();          // 强制取得控制权（最高优先级）
    void yieldControlToEcr();         // 交出控制权到集控室
    void yieldControlToBridge();      // 交出控制权到驾驶台

    // 直接主机控制
    void directStart();               // 直接起动主机
    void directStop();                // 直接停车
    void directAhead();               // 直接换向（正车）
    void directAstern();             // 直接换向（倒车）

    // 紧急操作
    void emergencyStop();             // 紧急停车（最高优先级，立即执行）
    void resetEmergencyStop();

    // 辅助功能
    void acknowledgeAlarms();
    void cancelSlowdown();
    void cancelShutdown();

signals:
    void initialized(bool success);
    void controlTaken();
    void startCommandSent();
    void stopCommandSent();
    void reverseCommandSent(int direction);
    void emergencyStopActivated();
    void emergencyStopReset();
};
```

#### 5.3.3 UI 页面

| 页面 | 文件 | 说明 |
|------|------|------|
| LocalMainPage | local_main_page.h/cpp | 主页面（直接控制操作） |
| LocalControlPage | local_control_page.h/cpp | 控制详情页面 |

### 5.4 车钟 DPU (dpu_ltu)

#### 5.4.1 模块概述

- **节点 ID**: NODE_LTU (0x06) 或 NODE_LTU2 (0x07)
- **对标**: Kongsberg ACC20 LTU (Lever Telegraph Unit)
- **功能**: 采集手柄位置、转换为 11 挡、周期发送车钟数据
- **可执行文件**: DpuLtu

#### 5.4.2 核心类 LtuController

```cpp
class LtuController : public DpuBase {
public:
    explicit LtuController(DpuNodeId nodeId, const LtuConfig &config, QObject *parent = nullptr);
    bool initialize() override;
    void processCanFrame(const CanFrame &frame) override;

    // 状态查询
    int leverPosition() const;        // 当前手柄位置 (rpm, -120~+120)
    TelegraphGear currentGear() const; // 当前挡位
    AuxTelegraphState auxState() const; // 辅车钟状态
    bool inCommand() const;            // 是否具有控制权
    LeverEncoder *encoder() const;    // 编码器实例

    // 测试/模拟接口
    void setLeverPosition(int position);
    void setAuxState(AuxTelegraphState state);
    void triggerEmergencyStop();
    void setInCommand(bool inCommand);

signals:
    void leverPositionChanged(int position, TelegraphGear gear);
    void emergencyStopTriggered();
    void auxStateChanged(AuxTelegraphState state);
    void wrongWayIndicatorChanged(bool on);
    void commandStateChanged(bool inCommand);
};
```

#### 5.4.3 LeverEncoder 手柄编码器

```cpp
class LeverEncoder : public QObject {
public:
    enum EncoderType { ENCODER_ANALOG = 0, ENCODER_DIGITAL = 1 };
    enum InputMode { INPUT_VOLTAGE = 0, INPUT_CURRENT = 1 };

    bool initialize();
    int readPosition();               // 读取手柄位置 (rpm, -120~+120)
    double rawValue() const;          // 原始 ADC 值

    // 测试接口
    void setSimulatedPosition(int position);

signals:
    void positionChanged(int position);
    void emergencyStopTriggered();
};
```

**编码器参数**（来自 `ltu_config.ini`）：

| 参数 | 默认值 | 说明 |
|------|--------|------|
| Type | analog | 编码器类型（analog/digital） |
| VoltageMin | 0.0 V | 最小电压 |
| VoltageMax | 10.0 V | 最大电压 |
| InputMode | voltage | 输入模式（voltage/current） |
| Hysteresis | 3 rpm | 滞回阈值，防止手柄在挡位边界抖动 |

#### 5.4.4 11 挡转换（带滞回）

手柄位置到挡位的转换采用带滞回的最近邻算法：

```cpp
inline TelegraphGear valueToGear(int value, TelegraphGear prevGear, int hysteresis = 4) {
    const int centers[] = {120, 96, 72, 48, 24, 0, -24, -48, -72, -96, -120};
    // 如果当前值在上一挡位的滞回范围内，保持不变
    // 否则选择最近的挡位
}
```

#### 5.4.5 周期发送

| 参数 | 值 | 说明 |
|------|-----|------|
| 手柄采样周期 | 10 ms | 读取编码器频率 |
| 车钟数据发送周期 | 50 ms | CAN 报文发送频率 |

### 5.5 数字调速器 DPU (dpu_dgu)

#### 5.5.1 模块概述

- **节点 ID**: NODE_DGU (0x04)
- **对标**: Kongsberg ACC20 DGU (Digital Governor Unit)
- **功能**: PID 转速闭环控制、燃油执行器驱动、临界转速回避、燃油限制管理
- **可执行文件**: DpuDgu

#### 5.5.2 核心类 DguController

```cpp
class DguController : public DpuBase {
public:
    bool initialize() override;
    void processCanFrame(const CanFrame &frame) override;

    // 转速控制
    void setRpmSetpoint(int rpm);          // 设置转速设定值
    void updateActualRpm(int rpm);          // 更新实际转速反馈
    int rpmSetpoint() const;
    int actualRpm() const;
    double fuelIndex() const;

    // 燃油限制管理
    void setSlowDownLimit(int rpm);         // 故障降速限制
    void setChiefEngineerLimit(int rpm);    // 轮机长限制
    void setManualLimit(int rpm);           // 手动限制
    void clearAllLimits();                  // 清除所有限制
    void emergencyStop();                   // 紧急停车

    // 模式控制
    void setManualMode(bool manual);        // 切换手动/自动模式
    void setManualOutput(double output);    // 手动输出值

    // 子对象访问
    PidController *pidController() const;
    FuelActuator *fuelActuator() const;
    DguConfig *config() const;

protected:
    void onDataRefresh() override;          // PID 控制循环 (50ms)

private:
    int applyCriticalRpmAvoidance(int setpoint) const;  // 临界转速回避
    double calculateFuelLimit(int rpm) const;             // 综合燃油限制计算
    void sendFuelData();                                   // 发送燃油数据到 CAN
};
```

#### 5.5.3 PidController PID 控制器

```cpp
class PidController : public QObject {
public:
    // PID 参数设置
    void setGains(double kp, double ki, double kd);
    void setOutputLimits(double min, double max);
    void setSampleTime(double ms);
    void setIntegralLimit(double limit);          // anti-windup
    void setDerivativeFilterAlpha(double alpha);   // 微分滤波

    // 控制计算
    double compute(double setpoint, double feedback);  // 返回燃油指数 0~100%
    void reset();                                        // 清除积分/微分状态

    // 模式控制
    void setManualMode(bool manual);
    void setManualOutput(double output);

    // 状态查询
    double output() const;
    double proportionalTerm() const;
    double integralTerm() const;
    double derivativeTerm() const;

signals:
    void outputChanged(double output);
    void modeChanged(bool manual);
};
```

#### 5.5.4 FuelActuator 燃油执行器

```cpp
class FuelActuator : public QObject {
public:
    bool initialize();
    void setFuelIndex(double fuelIndex);     // 设置燃油指数 (0~100%)
    void emergencyFuelCut();                  // 紧急断油
    void reset();

    double fuelIndex() const;                 // 当前燃油指数
    double rackPosition() const;              // 油门齿条实际位置
    bool fuelLimitActive() const;

    // 燃油限制管理
    void setFuelLimit(double limit);          // 设置限制值 (0~100%)
    double fuelLimit() const;
    void clearFuelLimit();

signals:
    void fuelIndexChanged(double index);
    void fuelLimitChanged(bool active, double limit);
};
```

### 5.6 主机接口 DPU (dpu_mei)

#### 5.6.1 模块概述

- **节点 ID**: NODE_MEI (0x05)
- **对标**: Kongsberg ACC20 MEI (Main Engine Interface Unit)
- **功能**: 主机遥控逻辑核心，传感器数据采集，执行机构驱动
- **可执行文件**: DpuMei

#### 5.6.2 核心类 MeiController

```cpp
class MeiController : public DpuBase {
public:
    bool initialize() override;
    void processCanFrame(const CanFrame &frame) override;

    // 主机控制方法
    void engineStart();              // 起动主机
    void engineStop();               // 停车
    void engineAhead();              // 换向到正车
    void engineAstern();             // 换向到倒车
    void engineEmergencyStop();      // 紧急停车
    void engineReset();              // 复位

    // 子对象访问
    EngineLogic *engineLogic() const;
    SensorInterface *sensorInterface() const;
    ActuatorInterface *actuatorInterface() const;
    MeiConfig *config() const;

protected:
    void onDataRefresh() override;    // 周期发送传感器数据

private slots:
    void onSensorDataUpdated();
    void onActuatorCommand(const QString &command, bool active);
    void onRunStateChanged(EngineRunState newState);
    void onDirectionChanged(EngineDirection newDir);
    void onStartFailed(StartFailReason reason);

private:
    void sendPressureData();         // 发送压力数据到 CAN
    void sendAlarmData(uint16_t alarmId, uint8_t alarmType, const QString &message);
};
```

#### 5.6.3 EngineLogic 主机遥控逻辑状态机

```
              +-----------+
              |  STOPPED   |<------------------+
              +-----+-----+                    |
                    |                          |
            (requestStart)              (requestStop)
                    |                          |
                    v                          |
              +-----------+                    |
              | STARTING  |                    |
              +-----+-----+                    |
                    |                          |
          (转速达到阈值)                (requestStop)
                    |                          |
                    v                          |
              +-----------+                    |
              |  RUNNING   |                   |
              +-----+-----+                    |
                    |                          |
            (requestStop)                      |
                    |                          |
                    v                          |
              +-----------+                    |
              | STOPPING   |-------------------+
              +-----------+
```

**换向状态机**：

```
  AHEAD <------> REVERSING <------> ASTERN
```

**EngineLogic 关键方法**：

```cpp
class EngineLogic : public QObject {
public:
    // 状态查询
    EngineRunState runState() const;        // STOPPED/STARTING/RUNNING/STOPPING
    EngineDirection direction() const;      // DIR_STOP/DIR_AHEAD/DIR_ASTERN
    bool isRunning() const;
    bool isStarting() const;
    bool isReversing() const;
    int startAttemptCount() const;
    StartFailReason lastFailReason() const;

    // 控制命令
    bool requestStart();                     // 返回 true=接受, false=拒绝
    void requestStop();
    bool requestReverse(EngineDirection targetDirection);
    void emergencyStop();
    void reset();

    // 传感器数据更新
    void updateSensorData(float startAirPressure, float lubeOilPressure,
                          bool turningGearOff, bool overspeed,
                          bool engineRunning, int actualRpm);

    // 参数设置
    void setStartTimeout(int seconds);              // 默认 30
    void setMaxStartAttempts(int count);            // 默认 3
    void setStartAirPressureThreshold(float bar);    // 默认 15
    void setReversingTimeout(int seconds);           // 默认 15
    void setRunningRpmThreshold(int rpm);            // 默认 20

signals:
    void runStateChanged(EngineRunState newState);
    void directionChanged(EngineDirection newDir);
    void startFailed(StartFailReason reason);
    void actuatorCommand(const QString &command, bool active);
    void alarmTriggered(int alarmId, const QString &message);
};
```

#### 5.6.4 SensorInterface 传感器接口

```cpp
class SensorInterface : public QObject {
public:
    bool initialize();
    void update();

    // 模拟量传感器 (5 路 AI)
    float startAirPressure() const;        // 起动空气压力 (bar, 0~40)
    float scavengePressure() const;        // 扫气压力 (bar, 0~3)
    float coolingWaterTemp() const;        // 冷却水温度 (deg C, 0~100)
    float lubeOilPressure() const;         // 滑油压力 (bar, 0~10)
    float exhaustTemp() const;             // 排气温度 (deg C, 0~600)

    // 开关量输入 (4 路 DI)
    bool turningGearDisengaged() const;     // 盘车机状态
    bool overspeedSwitch() const;          // 超速开关
    bool oilMistDetector() const;          // 油雾探测器报警
    bool engineRunning() const;            // 主机运转信号

    // 转速
    int actualRpm() const;                 // 实际转速 (rpm)

    // 测试/模拟接口
    void setStartAirPressure(float bar);
    void setScavengePressure(float bar);
    void setCoolingWaterTemp(float temp);
    void setLubeOilPressure(float bar);
    void setExhaustTemp(float temp);
    void setTurningGearDisengaged(bool disengaged);
    void setOverspeedSwitch(bool active);
    void setOilMistDetector(bool active);
    void setEngineRunning(bool running);
    void setActualRpm(int rpm);

signals:
    void sensorDataUpdated();
    void analogAlarm(int sensorId, float value, const QString &message);
    void digitalInputChanged(int inputId, bool active);
};
```

#### 5.6.5 ActuatorInterface 执行机构接口

```cpp
class ActuatorInterface : public QObject {
public:
    bool initialize();

    // 电磁阀控制 (5 路 DO)
    void setStartValve(bool active);               // CH0: 起动电磁阀
    void setStopValve(bool active);                // CH1: 停车电磁阀
    void setAheadReversingValve(bool active);       // CH2: 正车换向阀
    void setAsternReversingValve(bool active);      // CH3: 倒车换向阀
    void setFuelControl(bool fuelOn);               // CH4: 燃油泵给油/断油

    // 状态查询
    bool startValveActive() const;
    bool stopValveActive() const;
    bool aheadReversingValveActive() const;
    bool asternReversingValveActive() const;
    bool fuelControlOn() const;

    // 紧急操作
    void emergencyStop();     // 关闭所有输出
    void resetAll();         // 复位所有输出

signals:
    void actuatorChanged(int actuatorId, bool active);
};
```

### 5.7 安全单元 DPU (dpu_esu)

#### 5.7.1 模块概述

- **节点 ID**: NODE_ESU (0x01)
- **对标**: Kongsberg ACC20 ESU (Engine Safety Unit)
- **特点**: 独立于主控系统运行，确保安全功能不受主系统故障影响
- **可执行文件**: DpuEsu

#### 5.7.2 核心类 EsuController

```cpp
class EsuController : public DpuBase {
public:
    bool initialize() override;
    bool initialize(const QString &configPath);
    void processCanFrame(const CanFrame &frame) override;

    // 子系统访问
    SafetyLogic *safetyLogic() const;
    SafetySensor *safetySensor() const;
    EsuConfig *config() const;

protected slots:
    void onDataRefresh() override;    // 周期性发送状态和检查安全参数

private:
    void connectInternalSignals();
    void sendAlarmData(uint16_t alarmId, uint8_t alarmType, uint8_t alarmState, uint8_t cancellable);
    void sendSlowDownCommand(bool active);
    void sendShutDownCommand(bool active);
    void onSafetyCheckTick();         // 安全参数检查定时器槽

    SafetyLogic  *m_safetyLogic;      // 安全保护逻辑
    SafetySensor *m_safetySensor;     // 安全传感器接口
    EsuConfig    *m_config;           // 配置管理
    QTimer *m_safetyCheckTimer;       // 安全参数检查定时器
};
```

#### 5.7.3 6 项安全参数监测

| 参数 ID | 参数名称 | 报警等级 | 阈值 | 延时 | 可取消 |
|---------|---------|---------|------|------|--------|
| 0x0101 | 滑油压力低 | SHUT_DOWN | 2.0 bar | 5 秒 | 是 |
| 0x0102 | 冷却水温度高 | SLOW_DOWN | 95 deg C | 10 秒 | 是 |
| 0x0103 | 超速 | SHUT_DOWN | 132 rpm | 0 秒（立即） | 否 |
| 0x0104 | 排气温度高 | SLOW_DOWN | 450 deg C | 15 秒 | 是 |
| 0x0105 | 油雾浓度高 | SHUT_DOWN | 0.5 mg/L | 5 秒 | 是 |
| 0x0106 | 推力轴承温度高 | SLOW_DOWN | 85 deg C | 10 秒 | 是 |

#### 5.7.4 SafetyLogic 安全保护逻辑

```cpp
class SafetyLogic : public QObject {
public:
    void initialize(const EsuConfig *config);

    // 参数更新
    void updateLubeOilPressure(double pressure);
    void updateCoolingWaterTemp(double temp);
    void updateOverspeed(int rpm);
    void updateExhaustTemp(double temp);
    void updateOilMistDensity(double density);
    void updateThrustBearingTemp(double temp);
    void updateFromSensorData(const SafetySensorData &data);

    // 报警操作
    void cancelSlowDown();                              // 取消降速
    void cancelShutDown();                              // 取消停车
    void cancelAlarm(SafetyParamId paramId);
    void acknowledgeAlarm(SafetyParamId paramId);
    void acknowledgeAllAlarms();

    // 状态查询
    bool isSlowDownActive() const;
    bool isShutDownActive() const;
    AlarmState getAlarmState(SafetyParamId paramId) const;
    QMap<SafetyParamId, SafetyAlarmEntry> alarmEntries() const;
    int activeAlarmCount() const;

signals:
    void alarmTriggered(SafetyParamId paramId, AlarmType alarmType, const QString &message);
    void alarmCancelled(SafetyParamId paramId);
    void alarmStateChanged(SafetyParamId paramId, AlarmState newState);
    void slowDownCommand(bool active);      // 发送到 DGU/MEI
    void shutDownCommand(bool active);      // 发送到 DGU/MEI
};
```

#### 5.7.5 SafetySensor 安全传感器

```cpp
struct SafetySensorData {
    // 模拟量传感器
    double lubeOilPressure;        // 滑油压力 (bar), 正常范围 2.0~6.0
    double coolingWaterTemp;       // 冷却水温度 (deg C), 正常范围 60~90
    double exhaustTemp;           // 排气温度 (deg C), 正常范围 200~400
    double oilMistDensity;         // 油雾浓度 (mg/L), 正常范围 0~0.3
    double thrustBearingTemp;      // 推力轴承温度 (deg C), 正常范围 40~75

    // 开关量传感器
    bool   overspeedSwitch;        // 超速开关 (true=超速)
    bool   sensorValid;            // 传感器数据是否有效
};

class SafetySensor : public QObject {
public:
    bool initialize();
    SafetySensorData currentData() const;
    void updateSensorData();
    void setSimulatedData(const SafetySensorData &data);
    bool isSensorValid() const;

signals:
    void dataUpdated(const SafetySensorData &data);
    void sensorFault(const QString &description);
};
```

### 5.8 转速检测 DPU (dpu_rpmu)

#### 5.8.1 模块概述

- **节点 ID**: NODE_RPMU1 (0x02) 或 NODE_RPMU2 (0x03)
- **对标**: Kongsberg ACC20 RPMU (RPM Detector Unit)
- **特点**: 双冗余设计（RPMU1 + RPMU2），通过配置文件切换节点 ID
- **可执行文件**: DpuRpmu

#### 5.8.2 核心类 RpmuController

```cpp
class RpmuController : public DpuBase {
public:
    bool initialize() override;
    bool initialize(const QString &configPath);
    void processCanFrame(const CanFrame &frame) override;

    // 子系统访问
    RpmCalculator *rpmCalculator() const;
    RpmSensor *rpmSensor() const;
    RpmuConfig *config() const;

protected slots:
    void onDataRefresh() override;    // 周期性发送转速数据

private:
    void connectInternalSignals();
    void sendRpmData();               // 发送转速数据到 CAN
    void onRpmSampleTick();          // 转速采样定时器槽

    RpmCalculator *m_rpmCalculator;
    RpmSensor    *m_rpmSensor;
    RpmuConfig   *m_config;
    QTimer *m_rpmSampleTimer;
    DpuNodeId m_actualNodeId;         // 实际节点 ID (配置后确定)
};
```

#### 5.8.3 RpmCalculator 转速计算模块

```cpp
struct RpmCalcResult {
    int    rpm;              // 计算得到的转速 (rpm, -120~+120)
    int    filteredRpm;      // 滤波后的转速
    int    direction;        // 旋转方向: 1=正车, 0=停车, -1=倒车
    bool   valid;            // 数据是否有效
    bool   suddenChange;     // 是否检测到转速突变
    double rawFrequency;     // 原始频率 (Hz)
};

class RpmCalculator : public QObject {
public:
    void initialize(int pulsesPerRev, int samplePeriodMs, double filterAlpha);

    void processPulseCount(int pulseCount, int direction);
    RpmCalcResult result() const;
    int filteredRpm() const;
    int rawRpm() const;
    int direction() const;
    bool isValid() const;

    // 参数设置
    void setPulsesPerRev(int ppr);
    void setSamplePeriod(int ms);
    void setFilterAlpha(double alpha);
    void setSuddenChangeThreshold(int threshold);

    void reset();

signals:
    void rpmUpdated(int rpm, int direction);
    void suddenChangeDetected(int oldRpm, int newRpm);
    void validityChanged(bool valid);

private:
    int calculateByFrequency(int pulseCount);   // 频率测量法（中高转速）
    int calculateByPeriod(qint64 elapsedMs);     // 周期测量法（低转速）
    int applyLowPassFilter(int rawRpm);          // 一阶低通滤波
    bool checkSuddenChange(int newRpm);          // 转速突变检测
};
```

**转速计算参数**（来自 `rpmu_config.ini`）：

| 参数 | 默认值 | 说明 |
|------|--------|------|
| PulsesPerRev | 60 | 每转脉冲数 |
| SamplePeriod | 100 ms | 采样周期 |
| DirectionDetect | 1 | 方向检测使能 |
| SuddenChangeThreshold | 50 rpm/s | 转速突变报警阈值 |
| Alpha | 0.3 | 一阶低通滤波器系数 |

#### 5.8.4 RpmSensor 转速传感器

```cpp
struct RpmSensorData {
    int    pulseCount;       // 本采样周期脉冲计数
    int    direction;        // 旋转方向: 1=正车, 0=停车, -1=倒车
    bool   sensorAValid;     // 传感器 A 信号有效
    bool   sensorBValid;     // 传感器 B 信号有效（用于方向检测）
    qint64 timestamp;        // 采样时间戳 (ms)
};

class RpmSensor : public QObject {
public:
    bool initialize(int pulsesPerRev, bool directionDetect);
    RpmSensorData currentData() const;
    int pulseCount() const;
    int direction() const;
    void updateSensorData();

    // 测试/模拟接口
    void setSimulatedRpm(int rpm);
    void setSimulatedPulseCount(int count, int dir = 0);

    bool isSensorValid() const;
    void resetPulseCounter();

signals:
    void pulseCountUpdated(int count, int direction);
    void sensorFault(const QString &description);
    void suddenChangeDetected(int oldRpm, int newRpm);
};
```

---

## 第六章 模块间信号传输及联动分析

### 6.1 CAN 总线数据流总图

```
                          +-------+
                          |  LTU  |
                          | (0x06)|
                          +---+---+
                              |
                    CAN_FUNC_TELEGRAPH (0x80)
                    leverPosition, gear, auxState
                              |
                              v
+-------------+     +---------------------------+     +-------------+
|   RPMU1/2   |     |          ACP (0x0A)         |     |    ESU      |
|  (0x02/03)  |     |     系统核心控制面板        |     |   (0x01)    |
+------+------+     +------+------+------------+     +------+------+
       |                  |      |      |                   |
       | CAN_FUNC_RPM_DATA|      |      |    CAN_FUNC_ALARM  |
       | (0x10)           |      |      |    (0x40)          |
       +------------------>+      |      +<------------------+
       | rpm, direction   |      |      | alarmId, type     |
       |                  |      |      |                   |
       +------------------>+      |      |                   |
       | (DGU 也接收)      |      |      |                   |
                         |      |      |
              CAN_FUNC_ENGINE_CMD (0x90)    CAN_FUNC_SLOW_DOWN/SHUT_DOWN
              commandType, targetRpm        |
                         |      |           |
                         v      v           v
                  +------+------+     +----+----+
                  |     MEI      |     |   DGU   |
                  |   (0x05)     |     |  (0x04) |
                  +------+------+     +----+----+
                         |                  |
              CAN_FUNC_PRESSURE_DATA (0x20)  |
              startAirPressure              |
                         |                  |
                         +------------------>+
                         |                  |
                         v                  v
                    CAN_FUNC_FUEL_DATA (0x21)
                    fuelIndex, fuelLimitActive
                         |
                         +-------> ACP
```

### 6.2 车钟指令传输链路

```
LTU (车钟单元)                    ACP (驾驶台)                    MEI (主机接口)
+------------------+            +------------------+            +------------------+
| LeverEncoder     |            | BridgeController |            | MeiController    |
| readPosition()   |            |                  |            |                  |
|       |          |            |                  |            |                  |
|       v          |            |                  |            |                  |
| positionToGear() |            |                  |            |                  |
| (11挡+滞回)      |            |                  |            |                  |
|       |          |            |                  |            |                  |
|       v          |            |                  |            |                  |
| sendTelegraphData|            |                  |            |                  |
|       |          |            |                  |            |                  |
|       v          |   CAN0/1   |                  |   CAN0/1   |                  |
| [CAN 0x80]      |===========>| processCanFrame  |===========>| processCanFrame  |
| leverPosition   |            |       |          |            |       |          |
| gear            |            |       v          |            |       v          |
| auxState        |            | updateLeverPos   |            | engineStart()    |
| inCommand       |            |       |          |            | engineStop()     |
+------------------+            |       v          |            | engineAhead()    |
                               | sendEngineCmd   |            | engineAstern()   |
                               |       |          |            |       |          |
                               |       v          |            |       v          |
                               | [CAN 0x90]      |            | EngineLogic      |
                               | CMD_START/STOP  |            | 状态机执行       |
                               | CMD_SET_RPM     |            |       |          |
                               | CMD_REVERSE     |            |       v          |
                               +------------------+            | ActuatorInterface|
                                                              | setStartValve()  |
                                                              | setStopValve()   |
                                                              | setAheadRevValve |
                                                              | setAsternRevValve|
                                                              | setFuelControl() |
                                                              +------------------+
```

**数据流步骤**：

1. LTU 的 `LeverEncoder` 读取手柄位置（10ms 周期）
2. `LtuController::positionToGear()` 将手柄位置转换为 11 挡（带滞回）
3. `LtuController::sendTelegraphData()` 通过 CAN 发送 `CanMsgTelegraph`（50ms 周期）
4. ACP 的 `BridgeController::processCanFrame()` 接收车钟数据
5. ACP 更新 `EngineDataModel` 中的挡位和手柄位置
6. ACP 通过 CAN 发送 `CanMsgEngineCmd` 到 MEI
7. MEI 的 `MeiController::processCanFrame()` 接收控制命令
8. MEI 的 `EngineLogic` 状态机执行相应操作
9. MEI 的 `ActuatorInterface` 驱动电磁阀执行

### 6.3 转速闭环控制链路

```
RPMU (转速检测)                    DGU (数字调速器)                  主机
+------------------+            +------------------+            +------------------+
| RpmSensor        |            | DguController    |            |                  |
| updateSensorData()|            |                  |            |                  |
|       |          |            |                  |            |                  |
|       v          |            |                  |            |                  |
| RpmCalculator    |            |                  |            |                  |
| processPulseCount|            |                  |            |                  |
| calculateByFreq  |            |                  |            |                  |
| applyLowPassFilter|            |                  |            |                  |
|       |          |            |                  |            |                  |
|       v          |   CAN0/1   |                  |   硬件     |                  |
| sendRpmData()    |===========>| processCanFrame  |===========>| 燃油执行器       |
| [CAN 0x10]      |            |       |          |            | (油门齿条)       |
| currentRpm      |            |       v          |            |       |          |
| setpointRpm     |            | updateActualRpm  |            |       v          |
| direction       |            |       |          |            | 转速变化         |
+------------------+            |       v          |            |       |          |
                               | onDataRefresh()   |            |       v          |
                               | (50ms PID循环)    |            | RPMU 采集        |
                               |       |          |            | (脉冲计数)       |
                               |       v          |            +------------------+
                               | PidController     |                    ^
                               | compute()         |                    |
                               | setpoint-feedback |                    |
                               |       |          |                    |
                               |       v          |                    |
                               | applyCriticalRpm |                    |
                               | Avoidance()       |                    |
                               |       |          |                    |
                               |       v          |                    |
                               | calculateFuelLimit|                   |
                               |       |          |                    |
                               |       v          |                    |
                               | FuelActuator      |                    |
                               | setFuelIndex()    |                    |
                               |       |          |                    |
                               |       v          |                    |
                               | sendFuelData()    |                    |
                               | [CAN 0x21]       |                    |
                               +------------------+                    |
                                      |                                 |
                                      +-----------> ACP ----------------+
                                      |  (燃油指数显示)
                                      v
```

**数据流步骤**：

1. RPMU 的 `RpmSensor` 采集转速脉冲（100ms 周期）
2. `RpmCalculator::processPulseCount()` 计算原始转速（频率法/周期法）
3. `RpmCalculator::applyLowPassFilter()` 低通滤波（alpha=0.3）
4. `RpmuController::sendRpmData()` 发送 `CanMsgRpm` 到 CAN 总线
5. DGU 的 `DguController::processCanFrame()` 接收转速数据
6. DGU 的 `DguController::updateActualRpm()` 更新反馈值
7. DGU 的 `onDataRefresh()` 周期调用（50ms）：
   - `applyCriticalRpmAvoidance()` 临界转速回避
   - `calculateFuelLimit()` 综合燃油限制
   - `PidController::compute()` PID 计算
   - `FuelActuator::setFuelIndex()` 驱动执行器
8. DGU 发送 `CanMsgFuel` 到 ACP 显示

### 6.4 安全保护链路

```
传感器                    ESU (安全单元)                    ACP/DGU/MEI
+------------------+            +------------------+            +------------------+
| SafetySensor     |            | EsuController    |            |                  |
| updateSensorData |            |                  |            |                  |
|       |          |            |                  |            |                  |
|       v          |            |                  |            |                  |
| [模拟量采集]     |            |                  |            |                  |
| 滑油压力         |            |                  |            |                  |
| 冷却水温度       |            |                  |            |                  |
| 排气温度         |            |                  |            |                  |
| 油雾浓度         |            |                  |            |                  |
| 推力轴承温度     |            |                  |            |                  |
| 超速开关         |            |                  |            |                  |
+------------------+            |                  |            |                  |
                               |                  |            |                  |
                               | onSafetyCheckTick |            |                  |
                               | (50ms周期)        |            |                  |
                               |       |          |            |                  |
                               |       v          |            |                  |
                               | SafetyLogic      |            |                  |
                               | checkParameter() |            |                  |
                               |       |          |            |                  |
                               |       v          |            |                  |
                               | 参数超限?         |            |                  |
                               |   /         \    |            |                  |
                               |  /           \   |            |                  |
                               | v             v  |            |                  |
                               | 延时确认      立即|            |                  |
                               | (pending)    触发|            |                  |
                               |  |               |            |                  |
                               |  v               |            |                  |
                               | ALARM_ACTIVE     |            |                  |
                               |       |          |            |                  |
                               |       v          |            |                  |
                               | 判断报警等级      |            |                  |
                               |  /         \    |            |                  |
                               | v           v   |            |                  |
                               |SLOW_DOWN  SHUT_DOWN           |                  |
                               |  |            |   |            |                  |
                               |  v            v   |            |                  |
                               |  |     30秒可取消窗口          |                  |
                               |  |       |        |            |                  |
                               |  |    未取消     已取消         |                  |
                               |  |       |        |            |                  |
                               |  |       v        v            |                  |
                               |  |   执行降速   取消报警        |                  |
                               |  |       |                     |                  |
                               +--+-------+---------------------+                  |
                               |          |                                         |
                               |          v                                         |
                               |   sendSlowDownCommand() -----> DGU (降速至90rpm) |
                               |   sendShutDownCommand() -----> MEI (停车)        |
                               |   sendAlarmData() -----------> ACP (报警显示)      |
                               +---------------------------------------------------+
```

**数据流步骤**：

1. ESU 的 `SafetySensor::updateSensorData()` 采集 6 项安全参数
2. `EsuController::onSafetyCheckTick()` 周期检查（50ms）
3. `SafetyLogic::checkParameter()` 检查每个参数是否超限
4. 超限时进入 PENDING 状态（延时确认）
5. 延时结束后转为 ACTIVE 状态
6. 根据报警等级执行不同动作：
   - **SLOW_DOWN**: 发送降速命令到 DGU（降速至 90 rpm），30 秒内可取消
   - **SHUT_DOWN**: 发送停车命令到 MEI（断油停车），30 秒内可取消
7. 发送报警数据到 ACP 显示

### 6.5 控制权切换链路

```
请求方 (如 ECR)                           CAN 总线                         目标方 (如 Bridge)
+------------------+              +------------------+              +------------------+
| EcrController    |              |                  |              | BridgeController |
|                  |              |                  |              |                  |
| requestControl   |              |                  |              |                  |
| FromBridge()     |              |                  |              |                  |
|       |          |              |                  |              |                  |
|       v          |              |                  |              |                  |
| sendCanMessage() |              |                  |              |                  |
| CAN_FUNC_TRANSFER|              |                  |              |                  |
| _REQ (0x70)      |              |                  |              |                  |
| from=ECR(1)      |   CAN0/1    |                  |   CAN0/1    |                  |
| to=BRIDGE(2)     |=============>|                  |=============>|                  |
| type=REQUEST(0)  |              |                  |              | processCanFrame  |
+------------------+              |                  |              |       |          |
                                             |              |       v          |
                                             |              | transferRequested |
                                             |              | signal emitted    |
                                             |              |       |          |
                                             |              |       v          |
                                             |              | 操作员确认按钮    |
                                             |              |       |          |
                                             |              |       v          |
                                             |              | confirmTransfer  |
                                             |              |       |          |
                                             |              |       v          |
                                             |              | sendCanMessage() |
                                             |              |       |          |
                                             |              |       v          |
                                             |              | CAN_FUNC_TRANSFER |
                                             |              | _REQ (0x70)       |
                                             |              | from=BRIDGE(2)    |
                                             |              | to=ECR(1)         |
                                             |              | type=CONFIRM(1)   |
                                             |              |       |          |
                                             |              |       v          |
                                             |              | [CAN 0x70]        |
                                             |              |       |          |
                                             | <==============================|          |
                                             |              |                  |       |
                                             |              |                  |       v
                                             |              |                  | controlChanged
                                             |              |                  | signal emitted
                                             |              |                  |       |
                                             |              |                  |       v
                                             |              |                  | 控制权切换完成
                                             |              |                  | (5秒超时保护)
+------------------+              +------------------+              +------------------+
```

**特殊情况 -- 机旁强制取得控制权**：

```
LocalController
       |
       v
forceTakeControl()
       |
       v
forceSwitch(CONTROL_LOCAL)
       |
       v
[CAN 0x70] from=LOCAL, to=LOCAL, type=REQUEST
       |
       v
所有节点收到后立即切换控制位置到 LOCAL
(无需确认，最高优先级)
```

### 6.6 心跳与状态同步

所有 DPU 节点以 100ms 周期广播心跳报文：

```
节点1 (ACP)        节点2 (DGU)       节点3 (MEI)       ...     节点N (ESU)
    |                  |                  |                       |
    |---heartbeat----->|                  |                       |
    |                  |---heartbeat----->|                       |
    |                  |                  |                       |
    |<---heartbeat-----|                  |                       |
    |                  |<---heartbeat-----|                       |
    |                  |                  |                       |
    |  (100ms 周期，所有节点同时发送)       |                       |
    |                  |                  |                       |
    v                  v                  v                       v
+------------------------------------------------------------------+
|                    CAN 总线 (CAN0 + CAN1)                         |
+------------------------------------------------------------------+
    |                  |                  |                       |
    v                  v                  v                       v
各节点 processCanFrame() 处理心跳：
  - 更新节点状态表
  - 检测超时 (300ms)
  - 触发 nodeStateChanged 信号
  - 更新 UI 显示
```

**节点状态监控表**（由 ACP 维护）：

| 节点 | 最后心跳时间 | 状态 | CAN A | CAN B |
|------|------------|------|-------|-------|
| ESU (0x01) | T+0ms | ACTIVE | OK | OK |
| RPMU1 (0x02) | T+50ms | ACTIVE | OK | OK |
| RPMU2 (0x03) | T+80ms | ACTIVE | OK | FAULT |
| DGU (0x04) | T+20ms | ACTIVE | OK | OK |
| MEI (0x05) | T+10ms | ACTIVE | OK | OK |
| LTU (0x06) | T+40ms | ACTIVE | OK | OK |
| MPP (0x09) | T+60ms | ACTIVE | OK | OK |
| ACP (0x0A) | T+0ms | ACTIVE | OK | OK |

---

## 第七章 IO 接口详细定义

### 7.1 MEI 执行机构接口 (5 路 DO)

| 通道 | 方法 | 功能 | 正常状态 | 激活状态 |
|------|------|------|---------|---------|
| CH0 | `setStartValve(bool)` | 起动电磁阀 | 关闭（断电） | 打开（通电）-- 起动 |
| CH1 | `setStopValve(bool)` | 停车电磁阀 | 释放 | 激活 -- 断油停车 |
| CH2 | `setAheadReversingValve(bool)` | 正车换向阀 | 释放 | 激活 -- 正车换向 |
| CH3 | `setAsternReversingValve(bool)` | 倒车换向阀 | 释放 | 激活 -- 倒车换向 |
| CH4 | `setFuelControl(bool)` | 燃油泵给油/断油 | 给油（fuelOn=true） | 断油（fuelOn=false） |

**紧急停车操作**：`emergencyStop()` 关闭所有输出（所有电磁阀释放 + 燃油断油）。

### 7.2 MEI 传感器接口 (5 路 AI + 4 路 DI)

#### 模拟量输入 (5 路 AI)

| 通道 | 传感器 | 方法 | 量程 | 精度 | 单位 |
|------|--------|------|------|------|------|
| AI0 | 起动空气压力 | `startAirPressure()` | 0~40 | 0.1 | bar |
| AI1 | 扫气压力 | `scavengePressure()` | 0~3 | 0.01 | bar |
| AI2 | 冷却水温度 | `coolingWaterTemp()` | 0~100 | 0.1 | deg C |
| AI3 | 滑油压力 | `lubeOilPressure()` | 0~10 | 0.01 | bar |
| AI4 | 排气温度 | `exhaustTemp()` | 0~600 | 1 | deg C |

#### 开关量输入 (4 路 DI)

| 通道 | 传感器 | 方法 | 正常状态 | 报警状态 |
|------|--------|------|---------|---------|
| DI0 | 盘车机状态 | `turningGearDisengaged()` | true（脱开） | false（啮合） |
| DI1 | 超速开关 | `overspeedSwitch()` | false（正常） | true（超速） |
| DI2 | 油雾探测器 | `oilMistDetector()` | false（正常） | true（报警） |
| DI3 | 主机运转信号 | `engineRunning()` | false（停车） | true（运转） |

### 7.3 DGU 燃油执行器接口

| 接口 | 方法 | 说明 |
|------|------|------|
| 燃油指数输出 | `setFuelIndex(double)` | 设置燃油指数 (0~100%)，驱动油门齿条 |
| 紧急断油 | `emergencyFuelCut()` | 立即将燃油指数设为 0 |
| 复位 | `reset()` | 复位执行器到初始状态 |
| 燃油限制 | `setFuelLimit(double)` | 设置燃油限制值 (0~100%) |
| 位置反馈 | `rackPosition()` | 油门齿条实际位置反馈 (0~100%) |

### 7.4 ESU 安全传感器接口

| 通道 | 传感器 | 数据类型 | 正常范围 | 报警阈值 |
|------|--------|---------|---------|---------|
| -- | 滑油压力 | 模拟量 | 2.0~6.0 bar | < 2.0 bar (SHUT_DOWN) |
| -- | 冷却水温度 | 模拟量 | 60~90 deg C | > 95 deg C (SLOW_DOWN) |
| -- | 排气温度 | 模拟量 | 200~400 deg C | > 450 deg C (SLOW_DOWN) |
| -- | 油雾浓度 | 模拟量 | 0~0.3 mg/L | > 0.5 mg/L (SHUT_DOWN) |
| -- | 推力轴承温度 | 模拟量 | 40~75 deg C | > 85 deg C (SLOW_DOWN) |
| -- | 超速开关 | 开关量 | false | true (SHUT_DOWN, 132 rpm) |

### 7.5 RPMU 转速传感器接口

| 通道 | 传感器 | 说明 |
|------|--------|------|
| 传感器 A | 磁电式/光电式转速传感器 | 脉冲计数输入 |
| 传感器 B | 磁电式/光电式转速传感器 | 方向检测（相位差） |

**配置参数**：

| 参数 | 值 | 说明 |
|------|-----|------|
| PulsesPerRev | 60 | 每转脉冲数 |
| SamplePeriod | 100 ms | 采样周期 |
| DirectionDetect | 启用 | 双传感器方向检测 |

### 7.6 LTU 手柄编码器接口

| 接口 | 类型 | 说明 |
|------|------|------|
| 模拟量输入 | 0~10V 电压 | 手柄位置信号（或 4~20mA 电流） |
| 数字编码器 | 绝对值编码器 | 备选方案 |
| 应急停车按钮 | DI | 常闭触点 |
| 控制位置按钮 | DI x3 | Bridge/ECR/Local |
| 辅车钟按钮 | DI x3 | At Sea/Stand By/FWE |
| WRONG WAY 指示灯 | DO | 错向指示 |

---

## 第八章 配置参数汇总

### 8.1 节点 ID 分配表

| 节点 ID | 枚举名称 | 英文缩写 | 中文名称 | DPU 模块 |
|---------|---------|---------|---------|---------|
| 0x00 | NODE_BROADCAST | -- | 广播地址 | -- |
| 0x01 | NODE_ESU | ESU | 主机安全单元 | dpu_esu |
| 0x02 | NODE_RPMU1 | RPMU1 | 转速检测单元 1 | dpu_rpmu |
| 0x03 | NODE_RPMU2 | RPMU2 | 转速检测单元 2 (冗余) | dpu_rpmu |
| 0x04 | NODE_DGU | DGU | 数字调速单元 | dpu_dgu |
| 0x05 | NODE_MEI | MEI | 主机接口单元 | dpu_mei / dpu_local |
| 0x06 | NODE_LTU | LTU | 手柄车钟单元 | dpu_ltu |
| 0x07 | NODE_LTU2 | LTU2 | 冗余/侧翼车钟单元 | dpu_ltu |
| 0x08 | NODE_PBT | PBT | 按钮式车钟 | dpu_ecr |
| 0x09 | NODE_MPP | MPP | 多功能面板 | dpu_ecr |
| 0x0A | NODE_ACP | ACP | 驾驶台控制面板 | dpu_bridge |
| 0x0B | NODE_BWU | BWU | 翼台单元 (可选) | -- |

### 8.2 各模块配置参数表

#### 8.2.1 驾驶台 (dpu_bridge) -- bridge_config.ini

| 节 | 参数 | 默认值 | 说明 |
|-----|------|--------|------|
| [Node] | ID | 10 | 节点 ID |
| [Node] | Name | Bridge DPU | 节点名称 |
| [Node] | Type | BRIDGE | 节点类型 |
| [CAN] | Interface0 | vcan0 | CAN0 接口名 |
| [CAN] | Interface1 | vcan1 | CAN1 接口名 |
| [CAN] | BaudRate | 250000 | 波特率 (bps) |
| [Modbus] | Port | ttyS2 | 打印机串口 |
| [Modbus] | BaudRate | 19200 | 打印机波特率 |
| [Limits] | MinStableRpm | -120 | 最小稳定转速 |
| [Limits] | MaxRpm | 120 | 最大转速 |
| [Limits] | CriticalRpmLow | 40 | 临界转速下限 |
| [Limits] | CriticalRpmHigh | 60 | 临界转速上限 |
| [Alarms] | LubeOilPressureLow | 2 | 滑油压力低阈值 (bar) |
| [Alarms] | CoolingWaterTempHigh | 95 | 冷却水温度高阈值 (deg C) |
| [Alarms] | OverspeedLimit | 132 | 超速限制 (rpm) |
| [PID] | Kp | 1.5 | PID 比例增益 |
| [PID] | Ki | 0.05 | PID 积分增益 |
| [PID] | Kd | 0.1 | PID 微分增益 |

#### 8.2.2 集控室 (dpu_ecr) -- ecr_config.ini

| 节 | 参数 | 默认值 | 说明 |
|-----|------|--------|------|
| [Node] | ID | 9 | 节点 ID |
| [Node] | Name | ECR Control Unit | 节点名称 |
| [CAN] | Interface0 | vcan0 | CAN0 接口名 |
| [CAN] | Interface1 | vcan1 | CAN1 接口名 |
| [CAN] | BaudRate | 250000 | 波特率 |
| [Limits] | MinStableRpm | -120 | 最小稳定转速 |
| [Limits] | MaxRpm | 120 | 最大转速 |
| [Limits] | CriticalRpmLow | 40 | 临界转速下限 |
| [Limits] | CriticalRpmHigh | 60 | 临界转速上限 |
| [ECR] | PbtNodeId | 8 | PBT 节点 ID |
| [ECR] | MppNodeId | 9 | MPP 节点 ID |
| [ECR] | TransferTimeout | 5000 | 控制权切换超时 (ms) |

#### 8.2.3 机旁 (dpu_local) -- local_config.ini

| 节 | 参数 | 默认值 | 说明 |
|-----|------|--------|------|
| [Node] | ID | 5 | 节点 ID |
| [Node] | Name | Local Control Unit | 节点名称 |
| [CAN] | Interface0 | can0 | CAN0 接口名 |
| [CAN] | Interface1 | can1 | CAN1 接口名 |
| [CAN] | BaudRate | 250000 | 波特率 |
| [LOCAL] | MeiNodeId | 5 | MEI 节点 ID |
| [LOCAL] | StartAirMinPressure | 15 | 起动空气最低压力 (bar) |
| [LOCAL] | StartTimeout | 10000 | 起动超时 (ms) |
| [LOCAL] | ReverseTimeout | 5000 | 换向超时 (ms) |

#### 8.2.4 车钟 (dpu_ltu) -- ltu_config.ini

| 节 | 参数 | 默认值 | 说明 |
|-----|------|--------|------|
| [Node] | ID | 6 | 节点 ID (6=LTU, 7=LTU2) |
| [Encoder] | Type | analog | 编码器类型 |
| [Encoder] | VoltageMin | 0.0 | 最小电压 (V) |
| [Encoder] | VoltageMax | 10.0 | 最大电压 (V) |
| [Encoder] | InputMode | voltage | 输入模式 |
| [Encoder] | Hysteresis | 3 | 滞回阈值 (rpm) |
| [Timing] | TelegraphIntervalMs | 50 | 车钟数据发送周期 (ms) |
| [Timing] | SampleIntervalMs | 10 | 手柄采样周期 (ms) |
| [Buttons] | HasBridgeButton | true | 驾驶台按钮 |
| [Buttons] | HasEcrButton | true | 集控室按钮 |
| [Buttons] | HasLocalButton | true | 机旁按钮 |
| [Buttons] | HasAuxButtons | true | 辅车钟按钮 |
| [Buttons] | HasEmergencyStop | true | 应急停车按钮 |
| [Buttons] | HasWrongWayIndicator | true | WRONG WAY 指示灯 |

#### 8.2.5 数字调速器 (dpu_dgu) -- dgu_config.ini

| 节 | 参数 | 默认值 | 说明 |
|-----|------|--------|------|
| [Node] | ID | 4 | 节点 ID |
| [PID] | Kp | 1.5 | 比例增益 |
| [PID] | Ki | 0.05 | 积分增益 |
| [PID] | Kd | 0.1 | 微分增益 |
| [PID] | OutputMin | 0 | 输出下限 (%) |
| [PID] | OutputMax | 100 | 输出上限 (%) |
| [PID] | SampleTimeMs | 50 | 采样周期 (ms) |
| [PID] | IntegralLimit | 50 | 积分限幅 |
| [Limits] | CriticalRpmLow | 40 | 临界转速下限 |
| [Limits] | CriticalRpmHigh | 60 | 临界转速上限 |
| [Limits] | SlowDownLimit | 90 | 故障降速限制 (rpm) |
| [Limits] | ChiefEngineerLimit | 110 | 轮机长限制 (rpm) |
| [Limits] | ManualLimit | 100 | 手动限制 (rpm) |
| [Timing] | DataRefreshMs | 50 | 数据刷新周期 (ms) |
| [Timing] | HeartbeatMs | 100 | 心跳间隔 (ms) |

#### 8.2.6 主机接口 (dpu_mei) -- mei_config.ini

| 节 | 参数 | 默认值 | 说明 |
|-----|------|--------|------|
| [Node] | ID | 5 | 节点 ID |
| [Engine] | StartTimeout | 30 | 起动超时 (秒) |
| [Engine] | MaxStartAttempts | 3 | 最大连续起动次数 |
| [Engine] | StartAirPressureThreshold | 15 | 起动空气压力阈值 (bar) |
| [Engine] | ReversingTimeout | 15 | 换向超时 (秒) |
| [Engine] | RunningRpmThreshold | 20 | 判定运转转速阈值 (rpm) |
| [Analog] | StartAirPressureMin/Max | 0/40 | 起动空气压力量程 (bar) |
| [Analog] | ScavengePressureMin/Max | 0/3 | 扫气压力量程 (bar) |
| [Analog] | CoolingWaterTempMin/Max | 0/100 | 冷却水温度量程 (deg C) |
| [Analog] | LubeOilPressureMin/Max | 0/10 | 滑油压力量程 (bar) |
| [Analog] | ExhaustTempMin/Max | 0/600 | 排气温度量程 (deg C) |
| [Timing] | DataRefreshMs | 100 | 数据刷新周期 (ms) |
| [Timing] | HeartbeatMs | 100 | 心跳间隔 (ms) |

#### 8.2.7 安全单元 (dpu_esu) -- esu_config.ini

| 节 | 参数 | 默认值 | 说明 |
|-----|------|--------|------|
| [Node] | ID | 1 | 节点 ID |
| [Safety] | LubeOilPressureLow | 2.0 | 滑油压力低阈值 (bar) |
| [Safety] | LubeOilPressureLowDelay | 5 | 滑油压力低延时 (秒) |
| [Safety] | CoolingWaterTempHigh | 95 | 冷却水温度高阈值 (deg C) |
| [Safety] | CoolingWaterTempHighDelay | 10 | 冷却水温度高延时 (秒) |
| [Safety] | OverspeedLimit | 132 | 超速阈值 (rpm) |
| [Safety] | OverspeedDelay | 0 | 超速延时 (秒, 0=立即) |
| [Safety] | ExhaustTempHigh | 450 | 排气温度高阈值 (deg C) |
| [Safety] | ExhaustTempHighDelay | 15 | 排气温度高延时 (秒) |
| [Safety] | OilMistDensityHigh | 0.5 | 油雾浓度高阈值 (mg/L) |
| [Safety] | OilMistDensityHighDelay | 5 | 油雾浓度高延时 (秒) |
| [Safety] | ThrustBearingTempHigh | 85 | 推力轴承温度高阈值 (deg C) |
| [Safety] | ThrustBearingTempHighDelay | 10 | 推力轴承温度高延时 (秒) |
| [Alarms] | SlowDownCancelWindow | 30 | 降速取消窗口 (秒) |
| [Alarms] | ShutDownCancelWindow | 30 | 停车取消窗口 (秒) |
| [Alarms] | SafetyCheckInterval | 50 | 安全参数检查周期 (ms) |
| [Timing] | HeartbeatInterval | 100 | 心跳间隔 (ms) |
| [Timing] | DataRefreshInterval | 500 | 数据刷新周期 (ms) |

#### 8.2.8 转速检测 (dpu_rpmu) -- rpmu_config.ini

| 节 | 参数 | 默认值 | 说明 |
|-----|------|--------|------|
| [Node] | ID | 2 | 节点 ID (2=RPMU1, 3=RPMU2) |
| [Sensor] | PulsesPerRev | 60 | 每转脉冲数 |
| [Sensor] | SamplePeriod | 100 | 采样周期 (ms) |
| [Sensor] | DirectionDetect | 1 | 方向检测使能 |
| [Sensor] | SuddenChangeThreshold | 50 | 转速突变阈值 (rpm/s) |
| [Filter] | Alpha | 0.3 | 低通滤波器系数 |
| [Timing] | HeartbeatInterval | 100 | 心跳间隔 (ms) |
| [Timing] | RpmDataInterval | 100 | 转速数据发送周期 (ms) |
| [Timing] | StatusInterval | 500 | 状态数据发送周期 (ms) |

---

## 第九章 软硬件实施指南

### 9.1 开发环境

#### 9.1.1 目标平台

| 项目 | 说明 |
|------|------|
| 操作系统 | ARM 嵌入式 Linux (Buildroot/Yocto) |
| 处理器 | ARM Cortex-A 系列 |
| Qt 版本 | Qt 5.15.13 |
| 编译器 | GCC (ARM 交叉编译) |
| CAN 驱动 | SocketCAN (Linux 内核内置) |

#### 9.1.2 开发调试平台

| 项目 | 说明 |
|------|------|
| 操作系统 | Windows 11 + WSL2 (Ubuntu 22.04) |
| Qt 版本 | Qt 5.15.13 |
| 编译器 | GCC (Linux) / MSVC (Windows) |
| CAN 调试 | WSL2 + SocketCAN (vcan0/vcan1 虚拟接口) |
| 串口调试 | WSL2 + ttyS2 |

#### 9.1.3 依赖安装

```bash
# Linux/WSL2 依赖安装
sudo apt update
sudo apt install build-essential qmake qt5-default qtbase5-dev \
    qt5-qmake qttools5-dev libqt5serialbus5-dev libqt5serialport5-dev

# SocketCAN 工具
sudo apt install can-utils
```

### 9.2 构建系统 (qmake)

#### 9.2.1 项目结构

每个 DPU 模块是一个独立的 qmake 项目：

```
dpu_xxx/
├── dpu_xxx.pro          # qmake 项目文件
├── main.cpp             # 程序入口
├── xxx_config.ini        # 配置文件
├── src/
│   ├── core/             # 核心控制器
│   ├── config/           # 配置管理
│   ├── io/               # IO 接口
│   └── ui/               # UI 页面 (仅 GUI 模块)
├── Armbuild/             # ARM 构建输出
├── Wsl_build/            # WSL 构建输出
└── Winbuild/             # Windows 构建输出
```

#### 9.2.2 .pro 文件模板

```qmake
# Qt5 核心模块
QT += core gui widgets

# CAN/串口模块 (仅 Linux)
unix:!macx {
    QT += serialbus serialport
}

CONFIG += c++17
TARGET = DpuXxx
TEMPLATE = app

# 包含路径
INCLUDEPATH += \
    $$PWD \
    $$PWD/src \
    $$PWD/../common \
    $$PWD/../common/src \
    $$PWD/../common/src/core

# 平台特定配置
unix:!macx {
    target.path = /opt/acc20/bin
    INSTALLS += target
}

win32 {
    DEFINES += ACC20_DEV_MODE
    DEFINES += ACC20_NO_CAN_HARDWARE
    DEFINES += ACC20_NO_MODBUS_HARDWARE
}
```

#### 9.2.3 构建命令

```bash
# WSL/Linux 构建
cd acc20_system/dpu_bridge
qmake
make clean && make

# ARM 交叉编译 (需配置工具链)
qmake -spec linux-arm-gnueabi-g++
make

# Windows 构建 (使用 Qt Creator 或命令行)
qmake
nmake            # MSVC
# 或
mingw32-make     # MinGW
```

### 9.3 条件编译策略

系统通过预处理器宏实现条件编译，支持不同平台和开发模式：

| 宏定义 | 用途 | 说明 |
|--------|------|------|
| `ACC20_NO_CAN_HARDWARE` | CAN 硬件桩 | Windows 开发模式下使用桩实现替代真实 CAN 设备 |
| `ACC20_NO_MODBUS_HARDWARE` | Modbus 硬件桩 | Windows 开发模式下使用桩实现替代真实串口 |
| `ACC20_NO_HARDWARE` | IO 硬件桩 | 传感器/执行器使用模拟数据 |
| `ACC20_DEV_MODE` | 开发模式 | 启用调试输出和模拟数据 |
| `ACC20_DEBUG` | 调试版本 | 启用详细日志输出 |

**条件编译示例**（can_interface.h）：

```cpp
#ifndef ACC20_NO_CAN_HARDWARE
#include <QCanBusDevice>
#include <QCanBusFrame>
#endif

class CanInterface : public QObject {
private:
#ifndef ACC20_NO_CAN_HARDWARE
    QCanBusDevice *m_can0;    // 真实 CAN 设备
    QCanBusDevice *m_can1;    // 真实 CAN 设备
#endif
};
```

**条件编译示例**（sensor_interface）：

```cpp
void SensorInterface::update() {
#ifdef ACC20_NO_HARDWARE
    updateSimulatedData();     // 开发模式: 使用模拟数据
#else
    readAnalogInputs();        // 实际硬件: 从硬件 IO 读取
    readDigitalInputs();
#endif
}
```

### 9.4 测试框架

#### 9.4.1 系统测试模块 (system_test/)

系统提供独立的测试模块，用于验证各 DPU 模块功能：

```
system_test/
├── system_test.pro
├── main.cpp
├── test_config.ini
├── src/
│   ├── can_bus_simulator.h/cpp     # CAN 总线模拟器
│   └── dpu_node_simulator.h/cpp    # DPU 节点模拟器
└── tests/
    ├── test_can_protocol.h/cpp     # CAN 协议测试
    ├── test_bridge_dpu.h/cpp       # 驾驶台 DPU 测试
    ├── test_ecr_dpu.h/cpp          # 集控室 DPU 测试
    ├── test_dgu_dpu.h/cpp          # 调速器 DPU 测试
    ├── test_mei_dpu.h/cpp          # 主机接口 DPU 测试
    ├── test_esu_dpu.h/cpp          # 安全单元 DPU 测试
    └── test_control_transfer.h/cpp # 控制权切换测试
```

#### 9.4.2 CAN 总线模拟器

```cpp
class CanBusSimulator : public QObject {
    // 模拟 CAN 总线通信
    // 在无硬件环境下创建虚拟 CAN 网络
    // 支持节点注册、帧路由、延迟模拟
};

class DpuNodeSimulator : public QObject {
    // 模拟单个 DPU 节点
    // 可配置节点 ID、行为模式
    // 支持发送/接收特定 CAN 消息
};
```

#### 9.4.3 测试用例覆盖

| 测试模块 | 测试内容 |
|---------|---------|
| test_can_protocol | CAN ID 编解码、消息结构体序列化/反序列化、工具函数 |
| test_bridge_dpu | 驾驶台控制器初始化、车钟处理、控制权管理、报警管理 |
| test_ecr_dpu | 集控室按钮式车钟、控制权切换 |
| test_dgu_dpu | PID 控制计算、临界转速回避、燃油限制 |
| test_mei_dpu | 起动/停车/换向状态机、传感器采集、执行机构驱动 |
| test_esu_dpu | 安全参数监测、报警触发/取消、延时确认 |
| test_control_transfer | 三级控制权切换、超时保护、强制切换 |

### 9.5 部署流程

#### 9.5.1 ARM 目标部署

```bash
# 1. 交叉编译
cd acc20_system/dpu_bridge
/opt/acc20-toolchain/bin/qmake
make

# 2. 拷贝到目标设备
scp DpuBridge root@arm-target:/opt/acc20/bin/
scp bridge_config.ini root@arm-target:/opt/acc20/etc/

# 3. 配置 SocketCAN 接口
ip link set can0 up type can bitrate 250000
ip link set can1 up type can bitrate 250000

# 4. 启动各 DPU 节点
/opt/acc20/bin/DpuEsu &
/opt/acc20/bin/DpuRpmu &
/opt/acc20/bin/DpuDgu &
/opt/acc20/bin/DpuMei &
/opt/acc20/bin/DpuLtu &
/opt/acc20/bin/DpuEcr &
/opt/acc20/bin/DpuBridge &
```

#### 9.5.2 WSL 开发调试

```bash
# 1. 创建虚拟 CAN 接口
sudo modprobe vcan
sudo ip link add dev vcan0 type vcan
sudo ip link add dev vcan1 type vcan
sudo ip link set vcan0 up
sudo ip link set vcan1 up

# 2. 构建并运行
cd acc20_system/dpu_bridge
qmake && make
./DpuBridge &

# 3. 监控 CAN 总线 (另一个终端)
candump vcan0,vcan1

# 4. 发送测试帧
cansend vcan0 50080005#0102030405060708
```

#### 9.5.3 部署目录结构

```
/opt/acc20/
├── bin/
│   ├── DpuBridge       # 驾驶台控制面板
│   ├── DpuEcr          # 集控室控制单元
│   ├── DpuLocal        # 机旁控制单元
│   ├── DpuLtu          # 车钟单元
│   ├── DpuDgu          # 数字调速器
│   ├── DpuMei          # 主机接口单元
│   ├── DpuEsu          # 安全单元
│   └── DpuRpmu         # 转速检测单元
├── etc/
│   ├── bridge_config.ini
│   ├── ecr_config.ini
│   ├── local_config.ini
│   ├── ltu_config.ini
│   ├── dgu_config.ini
│   ├── mei_config.ini
│   ├── esu_config.ini
│   └── rpmu_config.ini
├── lib/                 # 共享库 (如有)
└── log/                 # 运行日志
```

---

## 附录 A：公共枚举定义汇总

### A.1 DPU 节点 ID

| 枚举值 | 名称 | 说明 |
|--------|------|------|
| 0x00 | NODE_BROADCAST | 广播地址 |
| 0x01 | NODE_ESU | 发动机安全单元 |
| 0x02 | NODE_RPMU1 | 转速检测单元 1 |
| 0x03 | NODE_RPMU2 | 转速检测单元 2 |
| 0x04 | NODE_DGU | 数字调速单元 |
| 0x05 | NODE_MEI | 主机接口单元 |
| 0x06 | NODE_LTU | 手柄车钟单元 |
| 0x07 | NODE_LTU2 | LTU 冗余/侧翼单元 |
| 0x08 | NODE_PBT | 按钮式车钟 |
| 0x09 | NODE_MPP | 多功能面板 |
| 0x0A | NODE_ACP | 驾驶台控制面板 |
| 0x0B | NODE_BWU | 翼台单元 |

### A.2 主机运行状态

| 枚举值 | 名称 | 说明 |
|--------|------|------|
| 0 | ENGINE_STOPPED | 停车状态 |
| 1 | ENGINE_STARTING | 起动中 |
| 2 | ENGINE_RUNNING | 运转中 |
| 3 | ENGINE_STOPPING | 停车中 |

### A.3 主机方向状态

| 枚举值 | 名称 | 说明 |
|--------|------|------|
| 0 | DIR_STOP | 停车 (无方向) |
| 1 | DIR_AHEAD | 正车 |
| 2 | DIR_ASTERN | 倒车 |

### A.4 安全参数 ID

| 枚举值 | 名称 | 说明 |
|--------|------|------|
| 0x0101 | SAFETY_LOBE_OIL_PRESSURE_LOW | 滑油压力低 |
| 0x0102 | SAFETY_COOLING_WATER_TEMP_HIGH | 冷却水温度高 |
| 0x0103 | SAFETY_OVERSPEED | 超速 |
| 0x0104 | SAFETY_EXHAUST_TEMP_HIGH | 排气温度高 |
| 0x0105 | SAFETY_OIL_MIST_DENSITY_HIGH | 油雾浓度高 |
| 0x0106 | SAFETY_THRUST_BEARING_TEMP | 推力轴承温度高 |

---

## 附录 B：DpuBase 抽象基类接口

所有 DPU 节点继承 `DpuBase` 抽象基类，统一接口如下：

```cpp
class DpuBase : public QObject {
public:
    explicit DpuBase(DpuNodeId nodeId, const QString &nodeName, QObject *parent = nullptr);
    virtual ~DpuBase();

    // 纯虚接口 (子类必须实现)
    virtual bool initialize() = 0;
    virtual void processCanFrame(const CanFrame &frame) = 0;
    virtual DpuNodeId getNodeId() const;
    virtual QString getNodeName() const;

    // 公共方法
    void sendCanFrame(CanFunctionType func, DpuNodeId dst, const QByteArray &data, uint8_t sub = 0);
    void sendCanFrame(const CanFrame &frame);
    void startHeartbeat(int intervalMs = 100);
    void stopHeartbeat();
    void sendStatus();                    // 广播节点状态
    void setCanInterface(CanInterface *canIf);
    void setNodeState(DpuNodeState state);

    DpuNodeState nodeState() const;
    QString firmwareVersion() const;

signals:
    void dataUpdated();
    void alarmTriggered(uint16_t alarmId, uint8_t alarmType, const QString &message);
    void nodeStateChanged(DpuNodeId nodeId, DpuNodeState newState);

protected slots:
    virtual void onHeartbeatTick();
    virtual void onDataRefresh();          // 子类重写，周期性发送数据

protected:
    DpuNodeId  m_nodeId;
    QString    m_nodeName;
    CanInterface *m_canInterface;
    QTimer *m_heartbeatTimer;
    QTimer *m_dataRefreshTimer;
    DpuNodeState m_nodeState;
    uint8_t m_fwMajor;
    uint8_t m_fwMinor;
    uint8_t m_heartbeatCounter;
};
```

---

## 附录 C：系统标志位定义

```cpp
struct SystemFlags {
    bool engineReady : 1;       // 主机准备就绪
    bool systemReady : 1;       // 系统准备就绪
    bool atSea : 1;             // 航行状态
    bool emergencyStop : 1;     // 紧急停车激活
    bool slowDownActive : 1;   // 自动降速激活
    bool shutDownActive : 1;   // 自动停车激活
    bool startLocked : 1;      // 起动闭锁
    bool wrongWay : 1;         // 错向报警
};
```

---

> **文档结束**
>
> 本文档基于 ACC20 分布式主机遥控系统源代码编写，涵盖系统架构、CAN 协议、各 DPU 模块功能、IO 接口定义、配置参数及实施指南。所有内容均与实际代码实现保持一致，可作为软硬件实施的权威参考。
