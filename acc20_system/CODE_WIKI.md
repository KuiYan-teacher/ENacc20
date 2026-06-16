# ACC20 分布式主机遥控系统 — 代码 Wiki

> **项目定位**：仿照 Kongsberg AutoChief C20 (ACC20) 的船舶主机遥控系统（Engine Remote Control System）。
> 采用 **分布式处理单元（DPU）架构**，各 DPU 通过 **双冗余 CAN 2.0B 总线** 通信。

---

## 1. 系统架构总览

### 1.1 系统层次

```
┌──────────────────────────────────────────────────────────┐
│                    GUI / 操作界面                        │
│  dpu_bridge (驾驶台), dpu_ecr (集控室), dpu_local (机旁) │
└───────────────────────────┬──────────────────────────────┘
                            │ CAN 消息 / Qt 信号
┌───────────────────────────▼──────────────────────────────┐
│                    公共层 common/                         │
│  DpuBase · CanInterface · CanProtocol · AppConfig · enums│
└───────────────────────────┬──────────────────────────────┘
                            │ CAN 2.0B 双冗余总线
┌───────────────────────────▼──────────────────────────────┐
│                    功能 DPU 节点                         │
│  LTU (车钟) · RPMU (转速) · DGU (调速器) · MEI (主机接口) │
│  ESU (安全) · PBT (集控室) · MPP (多功能面板) · ACP (驾驶台)│
└──────────────────────────────────────────────────────────┘
```

### 1.2 DPU 节点清单与节点 ID

| 节点 ID | 名称    | 全称                    | 所在子目录       | 核心职责                       |
|---------|---------|-------------------------|------------------|--------------------------------|
| 0x01    | ESU     | Engine Safety Unit      | `dpu_esu/`      | 超速/滑油/冷却水等安全保护    |
| 0x02    | RPMU1   | RPM Detector Unit 1     | `dpu_rpmu/`     | 主机实际转速采集              |
| 0x03    | RPMU2   | RPM Detector Unit 2     | `dpu_rpmu/`     | 冗余转速采集                   |
| 0x04    | DGU     | Digital Governor Unit   | `dpu_dgu/`      | PID 调速、燃油限制             |
| 0x05    | MEI     | Main Engine Interface   | `dpu_mei/`      | 起动/停车/换向、压力采集       |
| 0x06    | LTU     | Lever Telegraph Unit    | `dpu_ltu/`      | 手柄车钟（驾驶台）             |
| 0x07    | LTU2    | LTU Redundant / Wing    | `dpu_ltu/`      | 翼台车钟（冗余）                |
| 0x08    | PBT     | Pushbutton Telegraph    | `dpu_ecr/`      | 集控室按钮车钟                 |
| 0x09    | MPP     | Multi-Purpose Panel     | `dpu_local/`    | 机旁多功能面板                 |
| 0x0A    | ACP     | AutoChief Control Panel | `dpu_bridge/`   | 驾驶台控制面板（系统核心）     |
| 0x0B    | BWU     | Bridge Wing Unit        | (扩展)          | 翼台单元（可选）                |

> 枚举定义见 [`common/can_protocol.h`](file:///f:/Temp/boatLight/acc20/acc20_system/common/can_protocol.h#L24-L37) 中的 `DpuNodeId`。

### 1.3 总线通信与协议 (CAN 2.0B)

#### CAN ID 编码 (29-bit 扩展帧)

```
bits: [ 28..21 ] [ 20..13 ] [ 12..5 ] [ 4..0 ]
       func_type    src       dst        sub
```

* **func_type** — CAN 功能类型（`CanFunctionType`）
* **src** — 源节点 ID
* **dst** — 目标节点 ID（`0x00` 为广播）
* **sub** — 子类型/保留

#### 功能类型速查

| 值   | 功能类型                | 含义                                  |
|------|-------------------------|---------------------------------------|
| 0x10 | `CAN_FUNC_RPM_DATA`     | 转速数据 (RPMU → ACP/DGU)             |
| 0x20 | `CAN_FUNC_PRESSURE_DATA`| 压力/模拟量数据 (MEI → ACP)          |
| 0x21 | `CAN_FUNC_FUEL_DATA`    | 燃油指数数据 (DGU → ACP)              |
| 0x30 | `CAN_FUNC_STATUS_DATA`  | 节点状态数据 (各 DPU → 广播)          |
| 0x40 | `CAN_FUNC_ALARM_DATA`   | 报警数据 (ESU/MEI → ACP)              |
| 0x50 | `CAN_FUNC_COMMAND`      | 通用命令 (ACP → 各 DPU)               |
| 0x60 | `CAN_FUNC_HEARTBEAT`    | 心跳报文 (各 DPU → 广播)              |
| 0x70 | `CAN_FUNC_TRANSFER_REQ` | 控制权切换请求                        |
| 0x80 | `CAN_FUNC_TELEGRAPH`    | 车钟/副车钟数据 (LTU → ACP)           |
| 0x90 | `CAN_FUNC_ENGINE_CMD`   | 主机控制命令 (ACP → MEI/ESU)          |

#### 消息结构体 (8 字节 / `#pragma pack(1)`)

所有 CAN 消息体均为 **8 字节** 对齐结构体，由 `CanFrame::from<T>()` / `CanFrame::as<T>()` 编解码。核心结构体：

* `CanMsgRpm` — 实际转速/设定转速/方向
* `CanMsgPressure` — 起动空气压力/扫气压力
* `CanMsgFuel` — 燃油指数/燃油限制状态
* `CanMsgStatus` — 节点固件版本/总线状态
* `CanMsgAlarm` — 报警 ID/类型/状态
* `CanMsgTelegraph` — 手柄位置/挡位/辅车钟状态
* `CanMsgTransferReq` — 控制权切换请求/确认/拒绝
* `CanMsgHeartbeat` — 节点心跳/运行时间
* `CanMsgEngineCmd` — 主机命令/目标转速/方向

以上定义集中在 [`common/can_protocol.h`](file:///f:/Temp/boatLight/acc20/acc20_system/common/can_protocol.h#L56-L148)。

#### 11 挡车钟挡位 (`TelegraphGear`)

| 挡位 | 含义       | 目标转速 | 方向   |
|------|------------|---------|--------|
| 0    | 海上全速   | +120    | 正车   |
| 1    | 全速       | +96     | 正车   |
| 2    | 半速       | +72     | 正车   |
| 3    | 慢速       | +48     | 正车   |
| 4    | 微速       | +24     | 正车   |
| 5    | 停车       | 0       | —      |
| 6    | 微速       | -24     | 倒车   |
| 7    | 慢速       | -48     | 倒车   |
| 8    | 半速       | -72     | 倒车   |
| 9    | 全速       | -96     | 倒车   |
| 10   | 应急倒车   | -120    | 倒车   |

---

## 2. 目录结构与模块职责

```
acc20_system/
├── common/                              # 所有 DPU 共享的公共库
│   ├── src/core/enums.h                 # EngineDirection、AlarmId、SystemFlags
│   ├── can_protocol.h / .cpp            # CAN 协议核心 (节点ID、消息结构体、工具函数)
│   ├── can_interface.h / .cpp           # CAN 双冗余通信接口 (Qt SerialBus)
│   ├── canbus_stub.h                    # CAN 桩实现 (Windows 开发模式)
│   ├── dpu_base.h / .cpp                # DPU 节点抽象基类
│   └── app_config.h / .cpp              # 通用 INI 配置管理 (QSettings)
│
├── dpu_bridge/                          # 驾驶台 DPU (NODE_ACP, 0x0A) — GUI
│   ├── main.cpp                         # 程序入口
│   ├── mainwindow.h / .cpp              # 主窗口
│   ├── bridge_config.ini                # 本节点 INI 配置
│   └── src/
│       ├── core/
│       │   ├── bridge_controller.h/cpp  # 驾驶台主控 (聚合子系统)
│       │   ├── engine_data.h/cpp        # 主机实时数据模型
│       │   ├── control_position.h/cpp   # 三级控制权切换状态机
│       │   └── alarm_manager.h/cpp      # 报警触发/确认/取消/蜂鸣器
│       ├── config/
│       │   └── bridge_config.h/cpp      # 驾驶台特有配置
│       ├── comm/
│       │   └── printer_protocol.h/cpp   # 打印机协议
│       └── ui/
│           ├── widgets/
│           │   ├── accgauge.h/cpp       # 仪表盘控件
│           │   ├── ltulever.h/cpp       # 手柄车钟控件
│           │   └── segmentbar.h/cpp     # 段式指示条
│           ├── acp_control_page.h/cpp   # 控制页面
│           ├── acp_alarm_page.h/cpp     # 报警页面
│           ├── acp_limiter_page.h/cpp   # 限制器页面
│           └── acp_misc_page.h/cpp      # 杂项页面
│
├── dpu_ecr/                             # 集控室 DPU (NODE_PBT, 0x08) — GUI
│   ├── main.cpp
│   ├── mainwindow.h / .cpp
│   ├── ecr_config.ini
│   └── src/
│       ├── core/
│       │   ├── ecr_controller.h/cpp     # 集控室控制器 (PBT/MPP 合并)
│       │   ├── engine_data.h/cpp        # 本节点数据模型
│       │   └── control_position.h/cpp   # 控制权管理
│       ├── config/ecr_config.h/cpp
│       └── ui/
│           ├── ecr_main_page.h/cpp
│           ├── ecr_engine_page.h/cpp
│           └── ecr_alarm_page.h/cpp
│
├── dpu_local/                           # 机旁 DPU (NODE_MPP, 0x09) — GUI
│   ├── main.cpp
│   ├── mainwindow.h / .cpp
│   ├── local_config.ini
│   └── src/
│       ├── core/
│       │   ├── local_controller.h/cpp   # 机旁控制器
│       │   └── engine_data.h/cpp
│       ├── config/local_config.h/cpp
│       └── ui/
│           ├── local_main_page.h/cpp
│           └── local_control_page.h/cpp
│
├── dpu_ltu/                             # 车钟 DPU (NODE_LTU 0x06 / LTU2 0x07) — 无GUI
│   ├── main.cpp
│   ├── ltu_config.ini
│   └── src/
│       ├── core/ltu_controller.h/cpp    # 车钟控制器 (继承 DpuBase)
│       ├── io/lever_encoder.h/cpp       # 手柄编码器 (模拟量/数字量)
│       └── config/ltu_config.h/cpp
│
├── dpu_rpmu/                            # 转速 DPU (NODE_RPMU1 0x02 / RPMU2 0x03)
│   ├── main.cpp
│   ├── rpmu_config.ini
│   └── src/
│       ├── core/
│       │   ├── rpmu_controller.h/cpp    # 转速 DPU 控制器
│       │   └── rpm_calculator.h/cpp     # 转速计算 (滤波/滞回)
│       ├── io/rpm_sensor.h/cpp          # 转速传感器接口
│       └── config/rpmu_config.h/cpp
│
├── dpu_dgu/                             # 数字调速器 DPU (NODE_DGU, 0x04)
│   ├── main.cpp
│   ├── dgu_config.ini
│   └── src/
│       ├── core/
│       │   ├── dgu_controller.h/cpp     # 调速器主控
│       │   └── pid_controller.h/cpp     # PID 控制器 (标准位置式)
│       ├── io/fuel_actuator.h/cpp       # 燃油执行器接口
│       └── config/dgu_config.h/cpp
│
├── dpu_mei/                             # 主机接口 DPU (NODE_MEI, 0x05)
│   ├── main.cpp
│   ├── mei_config.ini
│   └── src/
│       ├── core/
│       │   ├── mei_controller.h/cpp     # MEI 主控
│       │   └── engine_logic.h/cpp       # 主机起停/换向逻辑状态机
│       ├── io/
│       │   ├── sensor_interface.h/cpp   # 压力/温度传感器接口
│       │   └── actuator_interface.h/cpp # 起动马达/换向阀执行机构接口
│       └── config/mei_config.h/cpp
│
├── dpu_esu/                             # 安全单元 DPU (NODE_ESU, 0x01)
│   ├── main.cpp
│   ├── esu_config.ini
│   └── src/
│       ├── core/
│       │   ├── esu_controller.h/cpp     # ESU 主控
│       │   └── safety_logic.h/cpp       # 安全保护逻辑 (参数监测/报警/动作)
│       ├── io/safety_sensor.h/cpp       # 安全参数传感器接口
│       └── config/esu_config.h/cpp
│
├── system_test/                         # 系统集成测试
│   ├── main.cpp
│   ├── system_test.pro
│   ├── test_config.ini
│   ├── src/
│   │   ├── test_runner.h/cpp            # 测试运行器
│   │   ├── can_bus_simulator.h/cpp     # CAN 总线模拟器
│   │   └── dpu_node_simulator.h/cpp    # DPU 节点模拟器
│   └── tests/
│       ├── test_can_protocol.h/cpp      # CAN 协议编解码测试
│       ├── test_bridge_dpu.h/cpp        # 驾驶台 DPU 测试
│       ├── test_ecr_dpu.h/cpp           # 集控室 DPU 测试
│       ├── test_mei_dpu.h/cpp           # 主机接口 DPU 测试
│       ├── test_dgu_dpu.h/cpp           # 调速器 DPU 测试
│       ├── test_esu_dpu.h/cpp           # 安全单元 DPU 测试
│       └── test_control_transfer.h/cpp  # 控制权切换流程测试
│
├── README.md                            # 系统概述与 DPU 介绍
├── Build.md                             # 构建指南 (Qt5, ARM 交叉编译, WSL)
├── CHANGELOG.md
└── setup_vcan.sh                        # Linux vcan 虚拟 CAN 接口设置脚本
```

---

## 3. 公共库详解 (common/)

### 3.1 DpuBase — 所有 DPU 的抽象基类

> **位置**：[`common/dpu_base.h`](file:///f:/Temp/boatLight/acc20/acc20_system/common/dpu_base.h#L17-L122)

所有功能 DPU 均继承 `DpuBase`，提供统一生命周期管理与通信能力。

#### 核心职责

1. 节点标识（`m_nodeId`, `m_nodeName`）
2. CAN 通信接口注入（`setCanInterface(CanInterface*)`）
3. 心跳定时器（默认 100ms，自动广播 `CAN_FUNC_HEARTBEAT`）
4. 数据刷新定时器（子类重写 `onDataRefresh()`）
5. 节点状态广播（`sendStatus()` → `CAN_FUNC_STATUS_DATA`）
6. 节点状态管理（`setNodeState(DpuNodeState)`）

#### 关键纯虚方法（子类必须实现）

| 方法签名                              | 职责                                         |
|---------------------------------------|----------------------------------------------|
| `bool initialize()`                   | 加载配置、初始化子系统、启动定时器           |
| `void processCanFrame(const CanFrame&)`| 分发来自 CAN 总线的消息到各子模块           |
| `DpuNodeId getNodeId() const`         | 返回本节点在 CAN 网络中的 ID                |

#### 子类实现的典型模式

```
initialize()
 ├── 加载 <Xxx>Config
 ├── 新建子对象 (Sensor/Logic/Encoder/PID…)
 ├── 内部 Qt 信号连接
 ├── setNodeState(DPU_READY)
 └── startHeartbeat(100)  +  setCanInterface(canIf)

processCanFrame(frame)
 ├── switch (frame.funcType())
 ├── 转发给子逻辑对象处理 (或直接修改状态)
 └── emit dataUpdated()

onDataRefresh()
 ├── 采集传感器/编码器
 ├── 计算/更新
 ├── sendCanFrame(CAN_FUNC_XXX, dst, payload)
```

#### 节点状态枚举 `DpuNodeState`

| 值   | 状态          | 含义                     |
|------|---------------|--------------------------|
| 0    | `DPU_NOT_READY` | 未就绪（初始化前）       |
| 1    | `DPU_READY`     | 就绪                     |
| 2    | `DPU_ACTIVE`    | 激活/工作中              |
| 3    | `DPU_FAULT`     | 故障                     |
| 4    | `DPU_OFFLINE`   | 离线                     |

#### `DpuBase` 的信号

* `dataUpdated()` — 数据刷新后 UI 绑定点
* `alarmTriggered(uint16_t alarmId, uint8_t alarmType, const QString& message)`
* `nodeStateChanged(DpuNodeId nodeId, DpuNodeState newState)`

---

### 3.2 CanInterface — 双冗余 CAN 通信

> **位置**：[`common/can_interface.h`](file:///f:/Temp/boatLight/acc20/acc20_system/common/can_interface.h#L26-L150)

封装 `QCanBusDevice`（或桩模式下的 `CanBusStub`），实现 CAN0/CAN1 **双冗余** 通道管理：

#### 关键特性

* **双通道发送** — 同一帧通过 CAN0/CAN1 同时发送
* **帧去重接收** — 同帧在 `FRAME_DEDUP_MS` 窗口内只处理一次
* **自动通道切换** — 任一通道心跳超时自动切换到备用通道
* **心跳超时检测** — `HEARTBEAT_INTERVAL_MS = 100ms`，`HEARTBEAT_TIMEOUT_MS = 300ms`
* **桩模式支持** — `#ifdef ACC20_NO_CAN_HARDWARE`，Windows 下无硬件时用桩模拟

#### 对外 API

| 方法                                  | 作用                                       |
|---------------------------------------|-------------------------------------------|
| `initialize(can0, can1, baud)`       | 初始化两个通道，返回至少一个成功标志     |
| `sendFrame(func, src, dst, data, sub)`| 构造 CAN ID 并发送                       |
| `sendFrame(const CanFrame&)`          | 裸帧发送                                 |
| `processIncomingFrame(frame, channel)`| 桩模式下手动喂入一帧                     |
| `startHeartbeat() / stopHeartbeat()`  | 心跳广播控制                            |
| `isConnected() / isRedundantHealthy()`| 通道健康查询                              |
| `activeChannel()`                     | 当前活动通道 0/1/-1                      |

#### 信号

* `frameReceived(const CanFrame&)` — 去重后的输入帧（连接到 DPU `processCanFrame`）
* `canStatusChanged(int channel, int healthy)` — 通道健康变化
* `channelSwitched(int newChannel)` — 活动通道切换
* `canError(const QString&)` — 错误日志

---

### 3.3 CanProtocol 工具函数

> **位置**：[`common/can_protocol.h`](file:///f:/Temp/boatLight/acc20/acc20_system/common/can_protocol.h) + `.cpp`

核心工具：

| 函数                                 | 作用                                   |
|--------------------------------------|----------------------------------------|
| `QString dpuNodeName(DpuNodeId)`     | 节点 → 英文缩写                        |
| `QString dpuNodeDescription(DpuNodeId)` | 节点 → 英文全称描述                  |
| `QString dpuStateString(DpuNodeState)`| 状态 → 字符串                          |
| `int gearNominalRpm(TelegraphGear)`  | 挡位 → 目标转速                        |
| `int gearDirection(TelegraphGear)`   | +1 / 0 / -1                            |
| `TelegraphGear valueToGear(int value, TelegraphGear prevGear, int hysteresis)` | 连续值 → 挡位（带滞回） |
| `QString gearNameCN(TelegraphGear)`   | 挡位中文名                            |
| `QString gearNameShort(TelegraphGear)`| 挡位英文缩写                          |

---

### 3.4 enums.h — 系统级共享枚举

> **位置**：[`common/src/core/enums.h`](file:///f:/Temp/boatLight/acc20/acc20_system/common/src/core/enums.h)

| 类型               | 含义                                             |
|--------------------|--------------------------------------------------|
| `EngineDirection`  | `ENGINE_DIR_STOP / AHEAD / ASIDE`               |
| `FuelLimitState`   | `FUEL_LIMIT_NONE / OVERRIDE / TEMPORARY`        |
| `AlarmId`          | `ALARM_ID_OVERSPEED / LOW_OIL_PRESSURE / HIGH_TEMPERATURE / START_FAILURE / REVERSE_FAILURE / COMMUNICATION_LOSS` |
| `SystemFlags`      | `engineReady / systemReady / atSea / emergencyStop / slowDownActive / shutDownActive / startLocked / wrongWay` (均为位段 bool) |

---

## 4. 驾驶台 DPU (dpu_bridge/)

> **节点 ID**：`NODE_ACP` (0x0A)
>
> **定位**：系统主控，聚合所有其他节点的控制视图。

### 4.1 BridgeController

> **位置**：[`dpu_bridge/src/core/bridge_controller.h`](file:///f:/Temp/boatLight/acc20/acc20_system/dpu_bridge/src/core/bridge_controller.h#L42-L150)

#### 聚合子系统

```
BridgeController (QObject, 继承 DpuBase)
 ├── EngineDataModel        * 实时状态数据模型
 ├── ControlPositionManager * 三级控制权状态机
 ├── AlarmManager           * 报警/蜂鸣器/紧急停车
 ├── BridgeConfig           * INI 配置
 └── CanInterface           * CAN 总线通信
```

#### 对外操作方法（由 UI/测试调用）

| 方法                                     | 作用                                        |
|------------------------------------------|-------------------------------------------|
| `updateLeverPosition(int pos)`           | 驾驶员手柄变化 → 发送车钟命令             |
| `requestControlChange(int target)`       | 请求切换到指定控制位置                    |
| `setLocalSwitchPosition(LocalSwitchPosition)` | 同步机旁转换开关状态                 |
| `setEcrSwitchPosition(EcrSwitchPosition)` | 同步集控室转换开关状态                  |
| `emergencyStop() / resetEmergencyStop()` | 紧急停车 / 复位                            |
| `acknowledgeAlarms()`                    | 确认所有激活报警                          |
| `cancelSlowdown() / cancelShutdown()`    | 取消降速/停车命令                          |
| `handleCanFrame(const CanFrame&)`        | 从 CanInterface 接收帧                    |

#### CAN 消息处理逻辑 (`processCanFrame`)

按 `func_type` 分发：

| 功能码           | 处理方式                                                         |
|------------------|------------------------------------------------------------------|
| RPM_DATA         | 写入 `EngineDataModel::currentRpm/setpointRpm`                   |
| PRESSURE_DATA    | 写入 `EngineDataModel::startAirPressure`                         |
| FUEL_DATA        | 写入 `EngineDataModel::fuelIndex` + 限制状态更新                 |
| ALARM_DATA       | 路由到 `AlarmManager::triggerAlarm` / 确认                        |
| TELEGRAPH        | 写入 `EngineDataModel`（同步 LTU 挡位）                          |
| TRANSFER_REQ     | 路由到 `ControlPositionManager::requestControl/confirmTransfer`  |
| STATUS_DATA      | 更新其他 DPU 节点在线状态                                       |
| HEARTBEAT        | 心跳应答（简单处理）                                             |
| ENGINE_CMD       | 回显/日志（ACP 通常作为命令源）                                  |

---

### 4.2 EngineDataModel

> **位置**：[`dpu_bridge/src/core/engine_data.h`](file:///f:/Temp/boatLight/acc20/acc20_system/dpu_bridge/src/core/engine_data.h#L36-L130)

**整个驾驶台 DPU 的唯一数据源**，所有 UI 页面均绑定其信号：

* **转速组**：`currentRpm / setpointRpm / leverPosition / startAirPressure / fuelIndex`
* **控制权**：`currentControl`（`ControlPosition`）
* **辅车钟**：`auxState`（`AUX_FWE / AUX_SBE / AUX_NAV`）
* **挡位**：`currentGear / previousGear`
* **系统标志**：`SystemFlags` (位段)
* **报警列表**：`QList<AlarmInfo>`，每个 `AlarmInfo` 含 id/名称/类型/激活/确认/时间戳

所有 setter 内部做脏检查后 emit 对应信号，UI 可直接绑定。

---

### 4.3 ControlPositionManager — 三级控制权状态机

> **位置**：[`dpu_bridge/src/core/control_position.h`](file:///f:/Temp/boatLight/acc20/acc20_system/dpu_bridge/src/core/control_position.h#L25-L115)

#### 控制位置优先级

```
机旁(LOCAL, priority=3) → 集控室(ECR, priority=2) → 驾驶台(BRIDGE, priority=1)
```

* **高 → 低**：无条件切换（`forceSwitch(pos)`）
* **低 → 高**：请求 + 确认 + 超时 5 秒（`requestControl(target)` → `confirmTransfer` / `rejectTransfer`）

#### 转换开关

* `LocalSwitchPosition`：`LOCAL`（机旁）/ `REMOTE`（远程），决定 ECR/BRIDGE 是否可用
* `EcrSwitchPosition`：`ECR` / `BRIDGE`，决定遥控时由哪一级操作

#### 主要信号

* `controlChanged(prev, current)`
* `transferRequested(from, to)`
* `transferTimeout(target)`
* `transferRejected(from, to)`
* `localSwitchChanged(pos)` / `ecrSwitchChanged(pos)`

---

### 4.4 AlarmManager

> **位置**：[`dpu_bridge/src/core/alarm_manager.h`](file:///f:/Temp/boatLight/acc20/acc20_system/dpu_bridge/src/core/alarm_manager.h#L21-L79)

#### 报警类型 (`AlarmType`)

| 值   | 类型                | 特性                             |
|------|---------------------|----------------------------------|
| 0    | `ALARM_NONE`        | —                                |
| 1    | `ALARM_WARNING`     | 不触发动作，仅告警               |
| 2    | `ALARM_SLOW_DOWN`   | 触发降速，30 秒可取消窗口        |
| 3    | `ALARM_SHUT_DOWN`   | 触发停车，可调取                |

#### 关键方法

* `triggerAlarm(id, name, type, desc)` — 激活报警、蜂鸣、CAN 发送
* `clearAlarm(id)` / `acknowledgeAllAlarms()`
* `cancelShutdown()` / `cancelSlowdown()` — 30 秒窗口内操作员取消
* `triggerEmergencyStop()` / `resetEmergencyStop()`
* `isBuzzerActive() const` — 蜂鸣器状态

内部使用 `QMap<int, QTimer*> m_cancelTimers` 为每个可取消报警管理取消窗口。

---

### 4.5 UI 页面与自定义控件

| 文件           | 职责                                     |
|----------------|------------------------------------------|
| `acp_control_page`    | 主机控制页面（车钟、起停按钮）           |
| `acp_alarm_page`      | 报警列表与确认按钮                       |
| `acp_limiter_page`    | 限制器（燃油限制、临界转速回避）          |
| `acp_misc_page`       | 杂项/设置                                |
| `accgauge`            | 指针式仪表盘控件（转速/压力）             |
| `ltulever`            | 手柄车钟可视化控件                        |
| `segmentbar`          | 段式指示条                                |

---

## 5. 集控室 DPU (dpu_ecr/)

> **节点 ID**：`NODE_PBT` (0x08) + `NODE_MPP` (0x09) 合并实现
>
> **定位**：集控室操作员界面 + 机旁多功能面板的服务器端。

### 5.1 EcrController

> **位置**：[`dpu_ecr/src/core/ecr_controller.h`](file:///f:/Temp/boatLight/acc20/acc20_system/dpu_ecr/src/core/ecr_controller.h#L23-L134)

**与 BridgeController 的区别**：

1. 操作模式从 **手柄车钟** 变为 **按钮式车钟**（按下 `+/-` 或数字键而非拖动手柄）
2. 对外 API：`sendTelegraphCommand(TelegraphGear)` / `sendTelegraphRpm(int rpm)`
3. 控制权语义：`requestControlFromBridge()`（从驾驶台夺取），`yieldControlToLocal()`（向机旁交出）
4. 无报警管理器（报警仍由驾驶台集中展示），仅提供 `acknowledgeAlarms/cancelSlowdown` 转发

子系统：`EngineDataModel` + `ControlPositionManager` + `EcrConfig`。

---

## 6. 机旁 DPU (dpu_local/)

> **节点 ID**：`NODE_MPP` (0x09)
>
> **定位**：机旁控制，**最高优先级**，可无条件强制夺取控制权。

### 6.1 LocalController

* 继承 `DpuBase`
* 具有最高控制权 — `ControlPositionManager::forceSwitch(CONTROL_LOCAL)`
* 操作：机旁起停/换向/紧急停车
* 提供本地操作页面（`local_main_page` / `local_control_page`）
* 通过 `local_config.ini` 配置本地参数

---

## 7. 车钟 DPU (dpu_ltu/)

> **节点 ID**：`NODE_LTU` (0x06) 或 `NODE_LTU2` (0x07)
>
> **定位**：无 GUI 的嵌入式节点，周期性采集手柄编码器并广播车钟数据。

### 7.1 LtuController

> **位置**：[`dpu_ltu/src/core/ltu_controller.h`](file:///f:/Temp/boatLight/acc20/acc20_system/dpu_ltu/src/core/ltu_controller.h#L35-L159)

#### 核心职责

1. 采样 `LeverEncoder`（模拟量 0-10V / 4-20mA，可配置）
2. 将连续手柄位置转换为 11 挡挡位（带滞回 `valueToGear`）
3. 每 50ms 发送 `CAN_FUNC_TELEGRAPH` → `CanMsgTelegraph{leverPosition, gear, auxState, inCommand}`
4. 采集辅车钟按钮 (`AUX_FWE / SBE / NAV`)
5. 采集应急停车按钮 → 广播 `CAN_FUNC_ENGINE_CMD{CMD_ESTOP}`
6. WRONG WAY 指示灯控制（方向与车钟指令不一致时点亮）

#### 子对象

* `LeverEncoder *m_encoder` — 编码器硬件抽象
* `const LtuConfig &m_config` — INI 配置引用

#### 信号

* `leverPositionChanged(int position, TelegraphGear gear)` — 手柄变化
* `emergencyStopTriggered()` — 急停
* `auxStateChanged(AuxTelegraphState)`
* `wrongWayIndicatorChanged(bool on)`
* `commandStateChanged(bool inCommand)`

#### 数据发送周期（典型 INI 配置）

* 手柄采样 `SampleIntervalMs = 10ms`
* 车钟数据帧 `TelegraphIntervalMs = 50ms`
* 心跳 `HeartbeatIntervalMs = 100ms`

---

### 7.2 LeverEncoder

> **位置**：[`dpu_ltu/src/io/lever_encoder.h/cpp`](file:///f:/Temp/boatLight/acc20/acc20_system/dpu_ltu/src/io/)

#### 能力

* 模拟量电压输入（0-10V） → 归一化为 `-120..+120`
* 电流输入（4-20mA）
* 数字编码器脉冲计数
* `ACC20_NO_HARDWARE` 模式下提供模拟/随机值，便于 Windows 开发调试

#### 配置项

`[Encoder]`：`Type`、`VoltageMin/Max`、`InputMode`、`Hysteresis`

---

## 8. 转速 DPU (dpu_rpmu/)

> **节点 ID**：`NODE_RPMU1` (0x02) 或 `NODE_RPMU2` (0x03)
>
> **定位**：采集主机实际转速，广播给 ACP 与 DGU，作为控制反馈。双冗余节点，两个 RPMU 互相热备。

### 8.1 RpmuController

> **位置**：[`dpu_rpmu/src/core/rpmu_controller.h`](file:///f:/Temp/boatLight/acc20/acc20_system/dpu_rpmu/src/core/rpmu_controller.h#L27-L89)

#### 子对象

* `RpmCalculator` — 滤波/平均/滞回，避免噪声误触发
* `RpmSensor` — 硬件采集（脉冲/磁电式/光电式）
* `RpmuConfig` — INI 配置，含节点 ID 选择（1 或 2）

#### 数据发送

周期发送 `CAN_FUNC_RPM_DATA → CanMsgRpm{ currentRpm, setpointRpm, direction, status }`，其中：
* `setpointRpm` = 从 ACP 收到的设定值（作为回声），也用于 RPMU 内部状态
* `status` = 1 有效 / 0 无效

---

## 9. 数字调速器 DPU (dpu_dgu/)

> **节点 ID**：`NODE_DGU` (0x04)
>
> **定位**：闭环转速控制、燃油限制、临界转速回避。

### 9.1 DguController

> **位置**：[`dpu_dgu/src/core/dgu_controller.h`](file:///f:/Temp/boatLight/acc20/acc20_system/dpu_dgu/src/core/dgu_controller.h#L23-L142)

#### 子对象

* `PidController *m_pid` — 标准位置式 PID
* `FuelActuator *m_actuator` — 燃油齿条执行器驱动
* `DguConfig *m_config` — INI 配置 (Kp/Ki/Kd, 死区, 限制值)

#### CAN 数据流

* **IN**：`CAN_FUNC_RPM_DATA` → `updateActualRpm(int rpm)`
* **IN**：`CAN_FUNC_ENGINE_CMD (CMD_SET_RPM)` → `setRpmSetpoint(int rpm)`
* **OUT**：`CAN_FUNC_FUEL_DATA` → `sendFuelData()`（每数据刷新周期）
* **OUT**：驱动 `FuelActuator`（燃油齿条 PWM / 步进）

#### PID 控制循环

```
onDataRefresh()
 ├── setpoint = applyCriticalRpmAvoidance(m_rpmSetpoint)
 ├── m_pid->compute(setpoint, m_actualRpm, dt)
 ├── fuelIndex = clamp(pid_output, 0, fuelLimitValue)
 ├── m_actuator->setFuelIndex(fuelIndex)
 └── sendFuelData()  // CanMsgFuel{fuelIndex, fuelRack, fuelLimitActive}
```

#### 燃油限制逻辑

多层限制取 **最严格**（最低燃油指数）：

1. `SlowDownLimit` — 故障降速（ESU 发出）
2. `ChiefEngineerLimit` — 轮机长限制（人为）
3. `ManualLimit` — 操作员手动限制
4. `CriticalRpmAvoidance` — 临界转速回避区间（禁止停留）

#### 紧急/模式控制

* `emergencyStop()` — 立即将燃油指数拉到 0
* `setManualMode(bool)` — 切换手动（绕过 PID，直接设定燃油指数）
* `setManualOutput(double)` — 手动输出设定 (0~100%)
* `clearAllLimits()` — 解除所有限制

---

### 9.2 PidController

标准位置式 PID：

```
u(k) = Kp·e(k) + Ki·Σ e(i)·dt + Kd·(e(k)-e(k-1))/dt
```

| 配置项        | 作用                                   |
|---------------|----------------------------------------|
| `Kp`          | 比例增益                               |
| `Ki`          | 积分增益                               |
| `Kd`          | 微分增益                               |
| `OutputMin`   | 输出下限（通常 0）                      |
| `OutputMax`   | 输出上限（通常 100）                    |
| `IntegralWindup` | 积分抗饱和                             |
| `DeadZone`    | 死区（避免在设定点附近抖动）            |

---

### 9.3 FuelActuator

* 与燃油齿条执行机构的接口（PWM / Modbus / 步进）
* 条件编译 `ACC20_NO_MODBUS_HARDWARE` 下使用桩实现
* 信号 `fuelIndexChanged(double)` 反馈实际输出

---

## 10. 主机接口 DPU (dpu_mei/)

> **节点 ID**：`NODE_MEI` (0x05)
>
> **定位**：直接驱动主机起动/停车/换向执行机构；采集起动空气、扫气等压力参数。

### 10.1 MeiController

> **位置**：[`dpu_mei/src/core/mei_controller.h`](file:///f:/Temp/boatLight/acc20/acc20_system/dpu_mei/src/core/mei_controller.h#L22-L104)

#### 子对象

* `EngineLogic` — 主机起动/停车/换向状态机（核心逻辑）
* `SensorInterface` — 压力/温度传感器采集
* `ActuatorInterface` — 起动马达、换向阀、燃油泵电磁阀驱动
* `MeiConfig` — INI 配置

#### 对外 API

| 方法                     | 对应 CAN 命令         | 说明                    |
|--------------------------|------------------------|-------------------------|
| `engineStart()`          | `CMD_START`            | 起动机啮合 + 供气起动 |
| `engineStop()`           | `CMD_STOP`             | 切断燃油               |
| `engineAhead()` / `engineAstern()` | `CMD_REVERSE` | 换向到正车/倒车         |
| `engineEmergencyStop()`  | `CMD_ESTOP`            | 紧急停车（机械 + 电气双切断） |
| `engineReset()`          | —                      | 清除故障标志           |

#### 数据发送

* `CAN_FUNC_PRESSURE_DATA` — 起动空气压力、扫气压力
* `CAN_FUNC_ALARM_DATA` — 起动失败、换向失败等报警

#### 内部信号流

```
EngineLogic::runStateChanged  →  MeiController  →  CanFrame(STATUS_DATA)
EngineLogic::startFailed      →  MeiController  →  CanFrame(ALARM_DATA)
EngineLogic::actuatorCommand  →  ActuatorInterface  →  硬件动作
SensorInterface::dataUpdated  →  MeiController::onSensorDataUpdated()  →  PRESSURE_DATA
```

---

### 10.2 EngineLogic

状态机（参考 Kongsberg ACC20 的主机逻辑）：

* **EngineRunState**：`STOPPED / STARTING / RUNNING / STOPPING / FAULT`
* **EngineDirection**：`STOP / AHEAD / ASTERN`
* **StartFailReason**：`LOW_AIR_PRESSURE / START_MOTOR_OVERLOAD / FAILED_TO_FIRE / ...`

关键规则：

1. 换向只能在 **主机停车状态** 执行
2. 起动空气压力低 → 禁止起动（`ALARM_ID_START_FAILURE`）
3. 方向与车钟指令不一致 → `WRONG WAY` 标志（`SystemFlags::wrongWay`）
4. 起动超时 → 自动切断起动马达并报警

---

## 11. 安全单元 DPU (dpu_esu/)

> **节点 ID**：`NODE_ESU` (0x01)
>
> **定位**：**独立于主控制链路** 的安全保护节点，直接对超速、滑油低压、冷却水高温等危险状态实施自动降速/停车。

### 11.1 EsuController

> **位置**：[`dpu_esu/src/core/esu_controller.h`](file:///f:/Temp/boatLight/acc20/acc20_system/dpu_esu/src/core/esu_controller.h#L27-L93)

子对象：`SafetyLogic`（报警决策）、`SafetySensor`（安全参数采集）、`EsuConfig`（参数阈值/延时配置）。

---

### 11.2 SafetyLogic

> **位置**：[`dpu_esu/src/core/safety_logic.h`](file:///f:/Temp/boatLight/acc20/acc20_system/dpu_esu/src/core/safety_logic.h#L76-L201)

#### 监控参数（示例）

| 参数              | 报警类型       | 阈值                  | 延时     |
|-------------------|----------------|-----------------------|----------|
| 主机超速          | SHUT_DOWN      | > 额定转速的 110%    | 3s       |
| 滑油压力低        | SLOW_DOWN / SHUT_DOWN | < 阈值 1/2         | 5s / 10s |
| 冷却水温度高      | SLOW_DOWN      | > 阈值                | 10s      |
| 排气温度高        | WARNING        | > 阈值                | 0s       |
| 油雾浓度          | SLOW_DOWN      | > 阈值                | 3s       |
| 推力轴承温度高    | SLOW_DOWN      | > 阈值                | 5s       |

#### 报警状态机

```
INACTIVE → (参数超限) → PENDING → (延时到期) → ACTIVE → (操作员确认) → ACKNOWLEDGED
              ↑                                          ↓
         参数恢复 ← (参数恢复正常) ← (取消/恢复) ← ACTIVE
```

* `PENDING`：延时阶段，防止误触发
* `ACTIVE`：已触发降速/停车命令；若 `type = SLOW_DOWN`，进入 **30 秒可取消窗口**
* `ACKNOWLEDGED`：已确认报警，后续需参数恢复才能清除

#### 数据结构

`QMap<SafetyParamId, SafetyAlarmEntry> m_alarms`

`SafetyAlarmEntry { config, state, pendingTimer, activeTimer, currentValue, cancelled }`

#### 对外操作

* `update{*}(value)` — 批量或单独更新传感器读数
* `cancelSlowDown() / cancelShutDown()` — 操作员在可取消窗口内取消
* `acknowledgeAlarm(id)` / `acknowledgeAllAlarms()`
* `isSlowDownActive() / isShutDownActive()` — 供其他模块查询

#### 信号驱动的命令流

`SafetyLogic::slowDownCommand(bool active)` → `EsuController` 发送 `CAN_FUNC_ENGINE_CMD{CMD_SLOW_DOWN / CMD_CANCEL_SLOWDOWN}`
`SafetyLogic::shutDownCommand(bool active)` → 发送 `CMD_ESTOP` / `CMD_CANCEL_SHUTDOWN`

---

## 12. 配置文件 (INI)

所有 DPU 节点共享 `QSettings` + INI 文件，格式一致：

```ini
[Node]
ID=0x0A
Name=Bridge DPU
Type=BRIDGE

[CAN]
Interface0=can0
Interface1=can1
BaudRate=250000

[Heartbeat]
IntervalMs=100
TimeoutMs=300

[Timing]
DataRefreshMs=50

[Encoder]               ; LTU 特有
Type=analog
VoltageMin=0.0
VoltageMax=10.0
InputMode=voltage
Hysteresis=3

[PID]                   ; DGU 特有
Kp=1.5
Ki=0.2
Kd=0.0
OutputMin=0.0
OutputMax=100.0

[Limits]
SlowDownRpm=60
CriticalRpmLow=40
CriticalRpmHigh=70

[SafetyParameters]      ; ESU 特有
OverspeedThreshold=132
LowOilPressure=2.0
HighCoolantTemp=95
...
```

> 公共解析：[`common/app_config.h/cpp`](file:///f:/Temp/boatLight/acc20/acc20_system/common/app_config.h)
> 节点特有：`<node>_config.h/cpp` 继承或组合 `AppConfig`

---

## 13. 系统数据流

### 13.1 驾驶台操作 → 主机动作（完整链路）

```
1. 驾驶员操作 ltulever 手柄
    ↓
2. BridgeController::updateLeverPosition(pos)
    ├─ EngineDataModel 设置 currentGear
    └─ sendCanFrame(CAN_FUNC_TELEGRAPH, NODE_ACP→NODE_LTU, {lever, gear, aux})
    ↓
3. LtuController::processCanFrame → 广播 CAN_FUNC_TELEGRAPH 给全网
    ↓
4. BridgeController 收到回显 TELEGRAPH 帧
    ├─ EngineDataModel 更新 setpointRpm (挡位转目标转速)
    └─ sendCanFrame(CAN_FUNC_ENGINE_CMD, NODE_ACP→NODE_DGU, {CMD_SET_RPM, rpm})
    ↓
5. DguController::processCanFrame(ENGINE_CMD) → setRpmSetpoint(rpm)
    └─ PID 循环: onDataRefresh() → FuelActuator.setFuelIndex()
    └─ sendCanFrame(CAN_FUNC_FUEL_DATA, NODE_DGU→NODE_ACP, {fuelIndex, limitActive})
    ↓
6. RPMU 周期性发送 CAN_FUNC_RPM_DATA (实际转速反馈)
    └─ DGU 接收 → updateActualRpm(rpm) 用于 PID 反馈
    └─ ACP 接收 → EngineDataModel.currentRpm 更新仪表盘
    ↓
7. MEI 发送 CAN_FUNC_PRESSURE_DATA (起动空气/扫气压力)
    └─ ACP 接收 → EngineDataModel.startAirPressure 更新
```

### 13.2 控制权切换

```
机旁 LOCAL (priority 3)
   ↑ (forceSwitch) 可无条件夺取
   ↓ (transfer request + confirm) 低→高须经确认
集控室 ECR (priority 2)
   ↑ (forceSwitch)
   ↓ (transfer request + confirm)
驾驶台 BRIDGE (priority 1)
```

* `ControlPositionManager::needsConfirmation(from, to)` 判断是否需要确认
* 5 秒无确认 → `transferTimeout` → 切换失败

### 13.3 安全保护

```
ESU SafetySensor 采样 → SafetyLogic.checkParameter()
 ├── (超限但在延时中) → 内部 PENDING
 ├── (延时到期 + 超限) → ACTIVE
 │    ├── alarmTriggered(id, type, message)  → CAN_FUNC_ALARM_DATA 广播
 │    ├── slowDownCommand(true)              → CAN_FUNC_ENGINE_CMD{CMD_SLOW_DOWN}
 │    └── shutDownCommand(true)              → CAN_FUNC_ENGINE_CMD{CMD_ESTOP}
 └── (参数恢复正常) → ALARM_INACTIVE + 回显清除
```

---

## 14. 构建与运行

> 详见 [`Build.md`](file:///f:/Temp/boatLight/acc20/acc20_system/Build.md) 与各子目录下的 `<dpu_*>.pro`

### 14.1 环境

| 平台     | Qt 版本 | 编译器       | 说明                  |
|----------|---------|--------------|-----------------------|
| WSL2     | Qt5.15.13 | GCC        | 原生开发调试          |
| ARM Linux | Qt5.15.13 | aarch64-linux-gnu | 目标板 (交叉编译) |
| Windows  | Qt5.15.x | MSVC 2017+  | 桩模式开发，无 CAN 硬件 |

### 14.2 条件编译宏

| 宏                       | 作用                                          |
|--------------------------|-----------------------------------------------|
| `ACC20_NO_CAN_HARDWARE`  | 使用 `CanBusStub`，无真实 CAN 硬件（Windows 开发） |
| `ACC20_NO_HARDWARE`      | 所有硬件接口（编码器/传感器）使用模拟数据       |
| `ACC20_NO_MODBUS_HARDWARE` | 无 Modbus 硬件（桩）                         |
| `ACC20_DEV_MODE`         | 开发模式（启用调试 UI 按钮）                  |
| `ACC20_DEBUG`            | 详细日志输出                                  |

### 14.3 构建流程 (WSL 示例)

```bash
# 切换到 WSL 原生工具链
source ~/toolchain-switch.sh
wsl-toolchain

# 编译驾驶台 DPU
cd dpu_bridge && mkdir -p build && cd build
/usr/lib/qt5/bin/qmake ../dpu_bridge.pro
make -j$(nproc)
./DpuBridge

# 编译车钟 DPU (无 GUI)
cd ../../dpu_ltu && mkdir -p build && cd build
/usr/lib/qt5/bin/qmake ../dpu_ltu.pro
make -j$(nproc)
./DpuLtu

# 编译系统测试
cd ../../system_test && mkdir -p build && cd build
/usr/lib/qt5/bin/qmake ../system_test.pro
make -j$(nproc)
./SystemTest
```

### 14.4 ARM 交叉编译

```bash
source ~/toolchain-switch.sh
arm-toolchain
cd dpu_bridge && mkdir -p arm_build && cd arm_build
$QMAKE ../dpu_bridge.pro
make -j$(nproc)
# 产物 → 拷贝到 ARM 板上 /opt/acc20/bin
```

### 14.5 虚拟 CAN 总线 (Linux vcan)

```bash
sudo modprobe vcan
sudo ip link add dev vcan0 type vcan
sudo ip link add dev vcan1 type vcan
sudo ip link set up vcan0
sudo ip link set up vcan1

# 监控
candump vcan0

# 发送测试帧
cansend vcan0 60060FFF#0A01010000000000   # 心跳
cansend vcan0 800A0FFF#4802010100000000   # 车钟数据
```

---

## 15. 系统测试 (system_test/)

> **定位**：使用 `CanBusSimulator` 模拟 CAN 总线 + 各 DPU 节点实例，完成端到端集成测试。

### 15.1 关键类

| 类                  | 作用                                            |
|---------------------|-------------------------------------------------|
| `CanBusSimulator`   | 模拟 CAN 总线，消息路由、广播支持、帧记录回放  |
| `DpuNodeSimulator`  | 创建 DPU 实例、注入测试数据、验证输出           |
| `TestRunner`        | 运行所有测试用例，汇总通过/失败                 |

### 15.2 测试用例

| 文件                           | 覆盖范围                                   |
|--------------------------------|-------------------------------------------|
| `test_can_protocol`            | CAN ID 编解码、消息结构体大小、工具函数    |
| `test_bridge_dpu`              | BridgeController 初始化、车钟命令发送、控制权 |
| `test_ecr_dpu`                 | EcrController 按钮车钟、控制权切换响应      |
| `test_mei_dpu`                 | 起动/停车/换向、压力数据发送、起动失败报警 |
| `test_dgu_dpu`                 | PID 响应、燃油限制、临界转速回避            |
| `test_esu_dpu`                 | 安全参数触发、降速/停车动作、取消窗口       |
| `test_control_transfer`        | 完整控制权切换流程 Bridge↔ECR↔LOCAL         |

---

## 16. 设计原则与关键约束

1. **分布式架构** — 每个 DPU 独立运行，单点故障不影响系统；CAN 广播模式天然解耦
2. **双冗余 CAN** — CAN0/CAN1 双通道，任一通道故障自动切换，对上层透明
3. **三级控制位置** — 机旁 > 集控室 > 驾驶台，确保紧急情况下就地操作可控
4. **安全单元独立** — ESU 不依赖 ACP/DGU，直连传感器并可独立发出停车命令
5. **固定 8 字节消息** — 所有 CAN 消息结构体为 8 字节，`#pragma pack(1)`，便于跨平台解析
6. **心跳/超时机制** — 每个 DPU 100ms 心跳广播，300ms 超时判定离线
7. **Qt 信号槽贯穿全项目** — 所有 DPU 内部/外部数据流通过信号槽连接，测试可 `QObject::connect` 注入

---

## 17. 源码阅读推荐路径

1. **协议入门** — [`common/can_protocol.h`](file:///f:/Temp/boatLight/acc20/acc20_system/common/can_protocol.h) → 理解 `DpuNodeId`、`CanFunctionType`、`CanFrame`
2. **基类理解** — [`common/dpu_base.h`](file:///f:/Temp/boatLight/acc20/acc20_system/common/dpu_base.h) → 所有 DPU 的生命周期模板
3. **主控制 DPU** — [`dpu_bridge/src/core/bridge_controller.h`](file:///f:/Temp/boatLight/acc20/acc20_system/dpu_bridge/src/core/bridge_controller.h) → 系统核心控制器结构
4. **数据模型** — [`dpu_bridge/src/core/engine_data.h`](file:///f:/Temp/boatLight/acc20/acc20_system/dpu_bridge/src/core/engine_data.h) → UI 绑定核心
5. **嵌入式 DPU** — [`dpu_ltu/src/core/ltu_controller.h`](file:///f:/Temp/boatLight/acc20/acc20_system/dpu_ltu/src/core/ltu_controller.h) / [`dpu_dgu/src/core/dgu_controller.h`](file:///f:/Temp/boatLight/acc20/acc20_system/dpu_dgu/src/core/dgu_controller.h) / [`dpu_esu/src/core/esu_controller.h`](file:///f:/Temp/boatLight/acc20/acc20_system/dpu_esu/src/core/esu_controller.h) → 三类典型嵌入式 DPU 实现模式
6. **测试参考** — `system_test/tests/` → 理解如何通过 `CanBusSimulator` 驱动集成测试

---

*本文档基于 `acc20_system/` 现有源码结构生成，为团队提供代码导航与设计说明。*
