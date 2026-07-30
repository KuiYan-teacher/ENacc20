# ACC20 System 修改记录

---

## 2026-07-25

### 设计文档与节点规划

1. **机旁 LCP 分配独立节点地址**
   - 节点地址：新增 `NODE_LCP (0x0C)`
   - 规划原因：避免 `dpu_local` 与 `dpu_mei` 共用 `NODE_MEI (0x05)`，保证心跳、源地址和故障诊断唯一
   - 职责边界：LCP 负责人机操作和命令发送，MEI 负责主机传感器、执行器及起停换向逻辑

2. **集控室节点身份统一**
   - `dpu_ecr` / CMU/MPP 统一使用 `NODE_MPP (0x09)`
   - `NODE_PBT (0x08)` 用于独立 PBT I/O 节点；组合部署时保留，不由 `dpu_ecr` 作为第二源地址使用

3. **现场物理部署基线**
   - 新增 `Filedocument/ACC20节点编号与现场物理部署规划.md`
   - 同步更新核心技术设计 DOCX/PPTX、控制权说明、README 和代码维基
   - 本次只确定文档基线，协议枚举、程序初始化、配置和测试将在后续代码修改中同步

---

## 2026-06-11

### 编译修复

1. **dpu_esu 编译错误修复**
   - 文件: `dpu_esu/src/core/safety_logic.h`
   - 问题: `SafetySensorData` 未定义
   - 修复: 添加 `#include "../io/safety_sensor.h"`

2. **dpu_dgu CAN接口配置修复**
   - 文件: `dpu_dgu/main.cpp`
   - 问题: CAN接口硬编码为 "can0"/"can1"，未读取配置文件
   - 修复: 修改配置文件路径为 `../dgu_config.ini`，从配置读取vcan接口名称

3. **dpu_esu CAN接口初始化修复**
   - 文件: `dpu_esu/main.cpp`
   - 问题: 未初始化CAN接口导致"CAN接口未设置"错误
   - 修复: 添加CAN接口创建和初始化逻辑，从配置文件读取vcan0/vcan1

### 配置文件更新

- `dpu_dgu/dgu_config.ini`: CAN接口配置为vcan0/vcan1
- `dpu_esu/esu_config.ini`: CAN接口配置为vcan0/vcan1
- `dpu_ltu/ltu_config.ini`: CAN接口配置为vcan0/vcan1

### 联调验证

所有DPU模块均已成功编译并通过vcan总线联调测试：
- dpu_bridge ✅
- dpu_dgu ✅  
- dpu_ecr ✅
- dpu_esu ✅
- dpu_ltu ✅

### 配置文件格式修复

修复所有DPU模块配置文件，解决INI格式解析问题：

1. **bridge_config.ini**
   - 问题: 使用C风格注释 `/* */`，QSettings无法正确解析
   - 修复: 改为INI标准分号注释 `;`
   - CAN接口: vcan0/vcan1

2. **esu_config.ini**
   - 问题: 使用C风格注释
   - 修复: 改为INI标准分号注释
   - CAN接口: vcan0/vcan1

3. **ltu_config.ini**
   - 问题: C风格注释 + CAN接口硬编码为can0/can1
   - 修复: 改为分号注释，CAN接口改为vcan0/vcan1

4. **rpmu_config.ini**
   - 问题: C风格注释 + CAN接口硬编码为can0/can1
   - 修复: 改为分号注释，CAN接口改为vcan0/vcan1

5. **mei_config.ini**
   - 问题: CAN接口硬编码为can0/can1
   - 修复: CAN接口改为vcan0/vcan1

6. **local_config.ini**
   - 问题: CAN接口硬编码为can0/can1
   - 修复: CAN接口改为vcan0/vcan1

### 代码修复

1. **dpu_bridge 配置文件路径修复**
   - 文件: `dpu_bridge/src/core/bridge_controller.cpp`
   - 问题: 配置文件路径硬编码为 `"bridge_config.ini"`，从执行目录加载失败
   - 修复: 改为 `"../bridge_config.ini"`，从源代码目录加载

2. **dpu_bridge 心跳发送修复**
   - 文件: `dpu_bridge/src/core/bridge_controller.cpp`、`dpu_bridge/main.cpp`
   - 问题: 心跳发送代码被注释，未实际发送到CAN总线
   - 修复: 添加 `sendCanFrame` 信号，连接到 CanInterface::sendFrame

3. **dpu_ecr CAN通讯修复**
   - 文件: `dpu_ecr/src/core/ecr_controller.h`、`dpu_ecr/src/core/ecr_controller.cpp`、`dpu_ecr/main.cpp`
   - 问题: CAN发送代码被注释，控制权切换无法通过CAN总线联动
   - 修复: 添加 `sendCanFrame` 信号和 `handleCanFrame` 槽函数，连接CAN接口

4. **dpu_local CAN通讯修复**
   - 文件: `dpu_local/src/core/local_controller.h`、`dpu_local/src/core/local_controller.cpp`、`dpu_local/main.cpp`
   - 问题: CAN发送代码被注释，机旁控制无法通过CAN总线联动
   - 修复: 添加 `sendCanFrame` 信号和 `handleCanFrame` 槽函数，连接CAN接口

5. **dpu_local 项目配置修复**
   - 文件: `dpu_local/dpu_local.pro`
   - 问题: 缺少common目录下的CAN相关源文件和头文件
   - 修复: 添加 `can_interface.cpp`、`can_protocol.cpp`、`dpu_base.cpp`、`app_config.cpp` 等源文件

---

## 格式说明

每次修改请按以下格式添加：

```markdown
## YYYY-MM-DD

### 修改类型（如：功能新增、Bug修复、代码重构、配置更新等）

1. **模块/文件名称**
   - 文件路径: `相对路径/文件名`
   - 修改内容: 描述具体修改
```
