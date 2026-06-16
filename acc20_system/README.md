# ACC20 分布式主机遥控系统

仿照 Kongsberg AC C20 系统的分布式主机遥控系统设计，基于 CAN 2.0B 总线通信，
采用多 DPU (Distributed Processing Unit) 节点架构，实现船舶主机的远程控制和监测。

---

## 1. 系统概述

ACC20 是一套船舶主机遥控系统，采用分布式处理单元 (DPU) 架构，
通过双冗余 CAN 总线连接各功能节点，实现：

- 主机起停控制 (起动/停车/换向)
- 车钟指令传输 (11挡手柄车钟)
- 转速调节 (PID 数字调速)
- 安全保护 (超速/滑油/冷却水等)
- 控制权切换 (驾驶台/集控室/机旁)
- 报警管理 (警告/降速/停车)

系统对标 Kongsberg AutoChief C20 (AC C20) 系统，
遵循海事规范设计，支持双通道 CAN 冗余通信。

---

## 2. 系统架构

```
                          +------------------+
                          |   驾驶台 (Bridge) |
                          |   dpu_bridge      |
                          |   NODE_ACP (0x0A) |
                          +--------+---------+
                                   |
              +--------------------+--------------------+
              |                    |                    |
     +--------+--------+  +------+------+  +--------+--------+
     |   CAN 0 (主)     |  |   CAN 1 (冗余)  |  |   CAN 总线      |
     |   250Kbps        |  |   250Kbps        |  |   双冗余架构    |
     +--------+--------+  +--------+--------+  +--------+--------+
              |                    |                    |
              +--------------------+--------------------+
                                   |
    +----------+----------+---------+---------+----------+----------+
    |          |          |         |         |          |          |
+---+---+ +---+---+ +----+----+ +--+---+ +--+---+ +----+----+ +---+---+
| LTU   | | LTU-2  | | ESU     | | RPMU | | DGU  | | MEI     | | PBT   |
| 0x06  | | 0x07   | | 0x01    | | 0x02 | | 0x04 | | 0x05    | | 0x08  |
|车钟   | |冗余车钟| |安全单元 | |转速   | |调速器| |主机接口 | |集控室 |
+-------+ +--------+ +---------+ +------+ +------+ +---------+ +-------+
                                       |              |
                                  +----+----+    +---+---+
                                  | RPMU-2  |    | MPP   |
                                  | 0x03    |    | 0x09  |
                                  |冗余转速 |    |多功能 |
                                  +---------+    |面板   |
                                                 +-------+
```

---

## 3. DPU 节点列表

| 节点ID | 名称 | 英文全称 | 功能说明 |
|--------|------|----------|----------|
| 0x01 | ESU | Engine Safety Unit | 发动机安全单元：超速保护、滑油低压、缸套水高温等安全保护 |
| 0x02 | RPMU-1 | RPM Detector Unit 1 | 转速检测单元1：采集主机实际转速 |
| 0x03 | RPMU-2 | RPM Detector Unit 2 | 转速检测单元2：冗余转速检测 |
| 0x04 | DGU | Digital Governor Unit | 数字调速单元：PID转速控制、燃油限制 |
| 0x05 | MEI | Main Engine Interface | 主机接口单元：起动/停车/换向执行、压力采集 |
| 0x06 | LTU | Lever Telegraph Unit | 手柄车钟单元：手柄位置采集、挡位转换 |
| 0x07 | LTU-2 | LTU Redundant/Wing | 冗余/翼台车钟单元 |
| 0x08 | PBT | Pushbutton Telegraph | 集控室按钮车钟：集控室控制操作 |
| 0x09 | MPP | Multi-Purpose Panel | 多功能面板：机旁控制操作 |
| 0x0A | ACP | AutoChief Control Panel | 驾驶台控制面板：系统核心控制 |
| 0x0B | BWU | Bridge Wing Unit | 翼台单元：可选扩展 |

---

## 4. CAN 总线通讯协议

### 4.1 CAN ID 编码 (29-bit 扩展帧)

```
  28 27 26 25 24 23 22 21 20 19 18 17 16 15 14 13 12 11 10  9  8  7  6  5  4  3  2  1  0
 +--+--+--+--+--+--+--+--+--+--+--+--+--+--+--+--+--+--+--+--+--+--+--+--+--+--+--+--+--+
 |     功能类型 (8-bit)    |     源节点 (8-bit)     |   目标节点 (8-bit)   | 子类型(5-bit) |
 +--+--+--+--+--+--+--+--+--+--+--+--+--+--+--+--+--+--+--+--+--+--+--+--+--+--+--+--+--+
```

### 4.2 功能类型

| 功能码 | 名称 | 说明 |
|--------|------|------|
| 0x10 | RPM_DATA | 转速数据 (RPMU -> ACP/DGU) |
| 0x20 | PRESSURE_DATA | 压力/模拟量数据 (MEI -> ACP) |
| 0x21 | FUEL_DATA | 燃油指数数据 (DGU -> ACP) |
| 0x30 | STATUS_DATA | 节点状态数据 (各DPU -> 广播) |
| 0x40 | ALARM_DATA | 报警数据 (ESU/MEI -> ACP) |
| 0x50 | COMMAND | 控制命令 (ACP -> 各DPU) |
| 0x60 | HEARTBEAT | 心跳报文 (各DPU -> 广播) |
| 0x70 | TRANSFER_REQ | 控制权切换请求 |
| 0x80 | TELEGRAPH | 车钟/副车钟数据 (LTU -> ACP) |
| 0x90 | ENGINE_CMD | 主机控制命令 (ACP -> MEI/ESU) |

### 4.3 车钟挡位 (11挡)

| 挡位 | 名称 | 英文 | 转速 (rpm) | 方向 |
|------|------|------|-----------|------|
| 0 | 海上全速 | Navigation Full | +120 | 正车 |
| 1 | 全速 | Full | +96 | 正车 |
| 2 | 半速 | Half | +72 | 正车 |
| 3 | 慢速 | Slow | +48 | 正车 |
| 4 | 微速 | Dead Slow | +24 | 正车 |
| 5 | 停车 | Stop | 0 | - |
| 6 | 微速 | Dead Slow | -24 | 倒车 |
| 7 | 慢速 | Slow | -48 | 倒车 |
| 8 | 半速 | Half | -72 | 倒车 |
| 9 | 全速 | Full | -96 | 倒车 |
| 10 | 应急倒车 | Emergency Astern | -120 | 倒车 |

### 4.4 控制位置 (优先级从高到低)

| 位置 | 优先级 | 说明 |
|------|--------|------|
| 机旁 (Local) | 最高 | 机旁直接控制，可强制切换 |
| 集控室 (ECR) | 中 | 集控室控制 |
| 驾驶台 (Bridge) | 最低 | 驾驶台遥控 |

---

## 5. 目录结构

```
acc20_system/
├── common/                     # 公共库 (所有DPU共享)
│   ├── can_protocol.h          # CAN协议定义 (节点ID、消息结构体、枚举)
│   ├── can_protocol.cpp        # CAN协议工具函数实现
│   ├── can_interface.h         # CAN双冗余通信接口
│   ├── can_interface.cpp       # CAN通信接口实现
│   ├── canbus_stub.h           # CAN桩实现 (Windows开发用)
│   ├── dpu_base.h              # DPU节点抽象基类
│   ├── dpu_base.cpp            # DPU基类实现
│   ├── app_config.h            # 应用配置管理
│   └── app_config.cpp          # 配置管理实现
│
├── dpu_bridge/                 # 驾驶台DPU (NODE_ACP)
│   ├── dpu_bridge.pro          # qmake工程文件
│   ├── main.cpp                # 程序入口
│   ├── mainwindow.h/cpp        # 主窗口
│   ├── bridge_config.ini       # 配置文件
│   └── src/
│       ├── core/               # 核心逻辑
│       │   ├── bridge_controller.h/cpp   # 驾驶台控制器
│       │   ├── engine_data.h/cpp         # 主机数据模型
│       │   ├── control_position.h/cpp    # 控制位置管理
│       │   └── alarm_manager.h/cpp       # 报警管理
│       ├── config/             # 配置管理
│       │   └── bridge_config.h/cpp
│       ├── comm/               # 通信协议
│       │   └── printer_protocol.h/cpp    # 打印机协议
│       └── ui/                 # 用户界面
│           ├── widgets/        # 自定义控件
│           │   ├── accgauge.h/cpp        # 仪表盘
│           │   ├── ltulever.h/cpp         # 车钟手柄
│           │   └── segmentbar.h/cpp      # 段式指示条
│           └── pages/          # 页面
│               ├── acp_control_page.h/cpp
│               ├── acp_alarm_page.h/cpp
│               ├── acp_limiter_page.h/cpp
│               └── acp_misc_page.h/cpp
│
├── dpu_ecr/                    # 集控室DPU (NODE_PBT)
│   ├── dpu_ecr.pro
│   ├── main.cpp
│   ├── mainwindow.h/cpp
│   ├── ecr_config.ini
│   └── src/
│       ├── core/
│       │   ├── ecr_controller.h/cpp
│       │   ├── engine_data.h/cpp
│       │   └── control_position.h/cpp
│       ├── config/
│       │   └── ecr_config.h/cpp
│       └── ui/
│           ├── ecr_main_page.h/cpp
│           ├── ecr_engine_page.h/cpp
│           └── ecr_alarm_page.h/cpp
│
├── dpu_local/                  # 机旁DPU (NODE_MPP)
│   ├── dpu_local.pro
│   ├── main.cpp
│   ├── mainwindow.h/cpp
│   ├── local_config.ini
│   └── src/
│       ├── core/
│       │   ├── local_controller.h/cpp
│       │   └── engine_data.h/cpp
│       ├── config/
│       │   └── local_config.h/cpp
│       └── ui/
│           ├── local_main_page.h/cpp
│           └── local_control_page.h/cpp
│
├── dpu_ltu/                    # 车钟DPU (NODE_LTU/LTU2)
│   ├── dpu_ltu.pro             # qmake工程文件
│   ├── main.cpp                # 程序入口 (无GUI)
│   ├── ltu_config.ini          # 配置文件
│   └── src/
│       ├── core/
│       │   └── ltu_controller.h/cpp    # 车钟控制器 (继承DpuBase)
│       ├── io/
│       │   └── lever_encoder.h/cpp     # 手柄编码器接口
│       └── config/
│           └── ltu_config.h/cpp        # 车钟配置管理
│
├── system_test/                # 系统集成测试
│   ├── system_test.pro         # qmake工程文件
│   ├── main.cpp                # 测试入口
│   ├── test_config.ini         # 测试配置
│   ├── src/
│   │   ├── test_runner.h/cpp           # 测试运行器
│   │   ├── can_bus_simulator.h/cpp     # CAN总线模拟器
│   │   └── dpu_node_simulator.h/cpp    # DPU节点模拟器
│   └── tests/
│       ├── test_can_protocol.h/cpp      # CAN协议测试
│       ├── test_bridge_dpu.h/cpp        # 驾驶台DPU测试
│       ├── test_ecr_dpu.h/cpp           # 集控室DPU测试
│       ├── test_mei_dpu.h/cpp           # 主机接口DPU测试
│       ├── test_dgu_dpu.h/cpp           # 调速器DPU测试
│       ├── test_esu_dpu.h/cpp           # 安全单元DPU测试
│       └── test_control_transfer.h/cpp  # 控制权切换测试
│
└── README.md                   # 本文件
```

---

## 6. 构建指南

### 6.1 前置条件

- Qt 5.12 或更高版本
- qmake 构建工具
- C++17 编译器 (GCC 7+ / MSVC 2017+)

### 6.2 Windows 开发构建

```bash
# 进入工程目录
cd acc20_system/dpu_bridge

# 生成 Makefile
qmake dpu_bridge.pro

# 构建
make          # 或 nmake (MSVC)
```

### 6.3 Linux ARM 目标构建

```bash
# 交叉编译 (ARM)
cd acc20_system/dpu_bridge
qmake dpu_bridge.pro
make

# 安装到目标平台
make install  # 安装到 /opt/acc20/bin
```

### 6.4 构建车钟DPU (无GUI)

```bash
cd acc20_system/dpu_ltu
qmake dpu_ltu.pro
make
```

### 6.5 构建系统测试

```bash
cd acc20_system/system_test
qmake system_test.pro
make

# 运行测试
./SystemTest
```

### 6.6 条件编译宏

| 宏 | 说明 |
|----|------|
| `ACC20_NO_CAN_HARDWARE` | 无CAN硬件，使用桩实现 (Windows开发) |
| `ACC20_NO_HARDWARE` | 无硬件 (编码器等)，使用模拟数据 |
| `ACC20_NO_MODBUS_HARDWARE` | 无Modbus硬件，使用桩实现 |
| `ACC20_DEV_MODE` | 开发模式 |
| `ACC20_DEBUG` | 调试模式 (输出详细日志) |

---

## 7. 配置说明

### 7.1 配置文件格式

所有DPU节点使用 INI 格式配置文件，基于 Qt QSettings 管理。

### 7.2 通用配置项

```ini
[Node]
ID=10                    # 节点ID (对应DpuNodeId枚举)
Name=Bridge DPU           # 节点名称
Type=BRIDGE               # 节点类型

[CAN]
Interface0=can0           # CAN0 接口名
Interface1=can1           # CAN1 接口名
BaudRate=250000           # 波特率 (AC C20标准: 250Kbps)

[Heartbeat]
IntervalMs=100            # 心跳发送间隔 (ms)
TimeoutMs=300             # 心跳超时阈值 (ms)

[Timing]
DataRefreshMs=50           # 数据刷新周期 (ms)
```

### 7.3 车钟DPU特有配置

```ini
[Encoder]
Type=analog               # 编码器类型: analog/digital
VoltageMin=0.0             # 最小电压 (V)
VoltageMax=10.0            # 最大电压 (V)
InputMode=voltage          # 输入模式: voltage/current
Hysteresis=3               # 滞回阈值 (rpm)

[Timing]
TelegraphIntervalMs=50     # 车钟数据发送周期 (ms)
SampleIntervalMs=10        # 手柄采样周期 (ms)
```

---

## 8. 各DPU模块详细说明

### 8.1 公共库 (common/)

所有DPU节点共享的公共代码：

- **can_protocol.h/cpp**: CAN协议核心定义，包括节点ID枚举、功能类型枚举、
  所有CAN消息结构体 (均为8字节，`#pragma pack(1)`)、CanFrame通用帧结构、
  工具函数 (节点名称、挡位转换、状态字符串等)。

- **can_interface.h/cpp**: CAN双冗余通信接口，管理CAN0/CAN1双通道，
  实现心跳检测、自动故障切换、帧去重。支持真实硬件 (Qt SerialBus) 和桩模式。

- **dpu_base.h/cpp**: DPU节点抽象基类，所有DPU控制器继承此类。
  提供统一的初始化接口、心跳定时器、CAN帧发送、状态管理。

- **app_config.h/cpp**: 通用配置管理，基于QSettings的INI格式。

### 8.2 驾驶台DPU (dpu_bridge/)

- **节点ID**: NODE_ACP (0x0A)
- **功能**: 系统核心控制节点，接收车钟指令、发送主机控制命令、
  管理控制权切换、显示主机状态和报警。
- **控制器**: BridgeController (聚合 EngineDataModel, ControlPositionManager, AlarmManager)
- **界面**: 包含控制页面、报警页面、限制器页面、杂项页面，
  自定义控件包括仪表盘 (AccGauge)、车钟手柄 (LtuLever)、段式指示条 (SegmentBar)。

### 8.3 集控室DPU (dpu_ecr/)

- **节点ID**: NODE_PBT (0x08)
- **功能**: 集控室控制操作，包括主机起停、转速设定、控制权切换。
- **控制器**: EcrController

### 8.4 机旁DPU (dpu_local/)

- **节点ID**: NODE_MPP (0x09)
- **功能**: 机旁控制操作，最高优先级，可强制切换控制权。
- **控制器**: LocalController

### 8.5 车钟DPU (dpu_ltu/)

- **节点ID**: NODE_LTU (0x06) 或 NODE_LTU2 (0x07)
- **功能**: 采集手柄位置信号、转换为11挡挡位、周期性发送车钟数据到CAN总线。
- **控制器**: LtuController (继承DpuBase)
  - 聚合 LeverEncoder (手柄编码器)
  - 50ms周期发送车钟数据 (CAN_FUNC_TELEGRAPH)
  - 处理控制权状态和WRONG WAY指示
  - 应急停车按钮采集
  - 辅车钟按钮采集 (At Sea/Stand By/FWE)
  - WRONG WAY指示灯控制
- **编码器**: LeverEncoder
  - 支持模拟量输入 (0-10V 或 4-20mA)
  - 位置到挡位转换 (带滞回，防止手柄抖动)
  - 条件编译: ACC20_NO_HARDWARE 时使用模拟数据
- **无GUI**: 纯后台进程，适用于嵌入式ARM平台

### 8.6 系统集成测试 (system_test/)

- **功能**: 模拟完整CAN总线环境，测试所有DPU节点之间的通讯。
- **CAN总线模拟器** (CanBusSimulator):
  - 模拟CAN总线，连接所有DPU节点
  - 消息路由: 根据CAN ID中的目标节点分发
  - 广播支持: 目标为NODE_BROADCAST的消息发送给所有节点
  - 消息记录和回放
- **DPU节点模拟器** (DpuNodeSimulator):
  - 创建各DPU节点的模拟实例
  - 注入测试数据
  - 验证输出行为 (帧计数、内容校验)
- **测试用例**:
  - CAN协议编解码测试 (ID编码、帧负载、结构体大小)
  - 各DPU节点初始化测试
  - 驾驶台操作测试 (车钟发送、控制权请求)
  - 集控室操作测试 (主机控制、控制权响应)
  - 主机接口逻辑测试 (起动/停车/换向)
  - 调速器PID控制测试 (转速数据接收、燃油数据发送)
  - 安全保护触发测试 (超速、降速、停车、报警广播)
  - 控制权切换流程测试 (Bridge->ECR, ECR->Local, Local强制, 完整循环)

---

## 9. 设计原则

1. **分布式架构**: 每个DPU节点独立运行，通过CAN总线通讯，单点故障不影响其他节点。
2. **双冗余CAN**: CAN0/CAN1双通道冗余，自动故障切换。
3. **优先级控制**: 机旁 > 集控室 > 驾驶台，确保紧急情况下可就地控制。
4. **安全保护**: ESU独立于控制链路，可直接触发紧急停车。
5. **标准化协议**: 所有CAN消息结构体为8字节，`#pragma pack(1)` 保证内存对齐。
6. **可测试性**: 通过CAN总线模拟器和节点模拟器实现完整的集成测试。
