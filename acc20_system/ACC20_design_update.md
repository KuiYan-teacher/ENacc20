# ACC20 分布式主机遥控系统 — 方案更新与联调说明

本文档基于现有实现（参见 `common/can_protocol.h`、`common/can_interface.cpp`、`system_test`）对总体设计进行优化，并给出使用 WSL/vcan 进行联调的具体建议与测试清单。

## 一、设计要点回顾（无需改变）
- 分布式 DPU 架构，每个节点职责单一（ACP/MEI/DGU/ESU/LTU/MPP/PBT）。
- 使用 CAN 2.0B 扩展帧（29-bit）编码功能/源/目标/子类型，负载固定 8 字节。
- 双路冗余 CAN（CAN0/CAN1），`CanInterface` 提供心跳、故障切换与帧去重机制。
- 提供桩模式（`ACC20_NO_CAN_HARDWARE` / `ACC20_NO_HARDWARE`）便于无硬件开发与 Windows 调试。

## 二、针对无硬件环境（WSL + vcan）的增强与配置建议
1. 目标：在 WSL 使用 `vcan0`/`vcan1` 模拟双路 CAN，实现各 DPU 进程间的完整链路测试（车钟→ACP→DGU/MEI→RPMU/ESU）。
2. 要点：
   - `CanInterface` 使用 Qt SocketCAN 后端时，直接指定接口名为 `vcan0`/`vcan1` 即可，无需代码改动。
   - 因为调速器与执行器在真实系统上通过 RS-485/Modbus 实现，建议添加抽象的 `ModbusInterface`（或使用现有 Modbus 库）并提供桩（`ModbusStub`）用于模拟回复，以在仿真中验证上层逻辑。
   - 在 INI 配置中明确区分“仿真模式”和“真实硬件模式”，例如新增 `Mode=simulation|hardware` 字段，以及 `CanInterface`/`ModbusInterface` 配置段。

## 三、硬件外设映射与软件接口（建议标准化）
- 驾驶台 ACP：外接手柄（车钟，模拟量或编码器）→ 驾驶台 DPU (`dpu_bridge`) 读取并发送 `CAN_FUNC_TELEGRAPH`。
- 集控室/机旁：按键/按钮车钟 → 对应 DPU（`dpu_ecr`/`dpu_local`）发送车钟命令。
- 调速器 DGU：与发动机控制系统的执行器通信通过 RS-485 Modbus，软件层应实现 `ModbusInterface`：发送设定转速/读取燃油、限制状态。
- 主机接口 MEI：采集压力、状态信号，执行起停/换向等，通过 CAN 与 ACP/DGU 通信；底层同样可能通过 Modbus 与主机控制器交互。

接口抽象建议：
- `ICanInterface`（已有 `CanInterface`）保持，增加对“仿真注入/拦截”回调支持。
- 新增 `IModbusInterface`：支持 `readRegister`、`writeRegister`、`subscribe`（或轮询）以及桩实现 `ModbusStub` 用于测试。
- 节点实现不直接操作物理设备，应通过上述接口注入（依赖注入），方便单元测试与集成测试。

## 四、配置与编译宏建议
- 保持并扩展现有宏：
  - `ACC20_NO_CAN_HARDWARE`（继续保留，用于 Windows 桩）
  - `ACC20_NO_MODBUS_HARDWARE`（新增：当定义时使用 `ModbusStub`）
  - `ACC20_SIMULATION_MODE`（可选：使系统整体进入仿真模式）
- INI 示例（新增 `Hardware` 段）：
```
[Hardware]
Mode=simulation
Can0=vcan0
Can1=vcan1
UseModbus=false
ModbusDevice=/dev/ttyS1
```

## 五、联调流程（WSL + vcan）
1. 在 WSL 启用 vcan：
```bash
sudo modprobe vcan
sudo ip link add dev vcan0 type vcan
sudo ip link add dev vcan1 type vcan
sudo ip link set vcan0 up
sudo ip link set vcan1 up
```
2. 启动系统测试模拟器（在 `system_test`）：
```bash
cd /mnt/f/Temp/boatLight/acc20/acc20_system/system_test/wsl_build
# 确保 qmake 生成的 Makefile 正确包含 ../../common （见 system_test.pro INCLUDEPATH）
make -j$(nproc)
./SystemTest
```
3. 使用 `candump vcan0` / `candump vcan1` 监控帧，验证心跳、车钟与控制命令。
4. 若需要 Modbus 层联调，运行 `ModbusStub` 进程或在 `dpu` 中启用 `ACC20_NO_MODBUS_HARDWARE`，用 stub 返回模拟传感器数据与执行应答。

## 六、必测场景与验收用例
- 心跳/节点在线性：全部 DPU 周期性心跳、超时探测与状态转发。
- 冗余切换：向 `vcan0` 注入故障（`ip link set vcan0 down`），验证 `CanInterface` 切换到 `vcan1` 并且不丢失关键命令（或能重传）。
- 车钟到执行闭环：从 LTU 发送车钟，ACP 发 `ENGINE_CMD` 到 MEI/DGU，模拟 RPMU 反馈转速变化，验证 PID 调节逻辑。
- 控制权切换冲突：并发从多个位置发起控制请求，验证优先级与确认/拒绝流程。
- 紧急停车：触发 ESU 报警并下发 E-STOP，验证系统进入安全状态并记录日志。
- Modbus 层交互：模拟 DGU/MEI 的 Modbus 应答，验证寄存器读写与异常处理。
- 负载与稳定性测试：高帧率（例如多节点 50ms 发送）下测延迟与丢包率，调整心跳/去重参数。

## 七、建议的代码/配置改动清单（可选实现）
1. 新增 `common/modbus_interface.h/.cpp` 与 `common/modbus_stub.h`（与 `canbus_stub.h` 类似）。
2. 在 `DpuBase::setCanInterface` 后增加 `setModbusInterface` 并通过 DI 注入。  
3. 在 `CanInterface` 中增加活动通道恢复滞后（例如需要连续 N 次心跳正常后才切回主通道）。
4. 关键发动机命令增加应用层确认（ACK）或序号/重传机制，避免丢帧导致动作丢失。
5. 在 `system_test` 中添加 Modbus 模拟器和对应测试用例（`tests/test_modbus_dgu.cpp`）。

## 八、实现文档与自动化脚本建议（我可以代为实现）
- 脚本：`scripts/start_vcan_and_tests.sh` — 创建 vcan、启动 `candump`、构建并运行 `SystemTest`、收集日志。
- 文档：把本文件合并到主 README，并在 `system_test` 增加 `README.md` 描述如何运行仿真。

---

文档已就绪，下一步我可以：
- 将此文档保存为 `acc20_system/ACC20_design_update.md`（已完成），或
- 生成 `scripts/start_vcan_and_tests.sh` 并把 `modbus_stub` 桩模板加入 `common/`，或
- 直接修改 `system_test.pro` / `system_test` 源代码以包含 Modbus 模拟支持。

请选择要我继续执行的下一步。