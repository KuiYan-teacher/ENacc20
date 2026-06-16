# ACC20 分布式主机遥控系统 构建指南

## 概述

本文档描述 ACC20 系统的构建环境配置，包括：

- **ARM 交叉编译**：生成嵌入式板卡运行的二进制
- **WSL 原生编译**：生成 WSL 中运行的二进制（用于开发调试）

---

## 一、环境要求

### 1.1 操作系统

| 系统 | 说明 |
|------|------|
| Windows 11 | 推荐，内置 WSLg |
| Windows 10 | 需手动配置 WSLg |

### 1.2 WSL 版本检查

```bash
wsl --version
# WSL version >= 0.58.0
```

---

## 二、工具链配置

### 2.1 ARM 交叉编译工具链（已配置）

| 项目 | 配置 |
|------|------|
| 路径 | `/opt/toolchain/aarch64/aarch64-linux-gnu/sysroot/opt/Qt/bin/qmake` |
| 目标平台 | ARM 嵌入式板卡 |

### 2.2 WSL 原生编译工具链（Qt5）

**安装命令**：

```bash
sudo apt update
sudo apt install -y qtbase5-dev qttools5-dev qt5-qmake
sudo apt install -y libqt5serialbus5-dev libqt5serialport5-dev
```

| 项目 | 配置 |
|------|------|
| Qt 版本 | Qt 5.15.13 |
| qmake 路径 | `/usr/lib/qt5/bin/qmake` |
| 目标平台 | WSL Ubuntu (x86_64) |

**注意**：Ubuntu 中没有 `qmake5` 命令，必须使用 `qmake -qt=5` 或直接使用路径。

---

## 三、WSLg 图形显示配置

### 3.1 Windows 11（自动支持）

```bash
# 检查 WSLg 是否启用
ls /mnt/wslg/
# 应显示: wayland-0, PulseAudio, Weston 等

# 检查 DISPLAY 环境变量
echo $DISPLAY
# WSLg 正常时应为 :0
```

### 3.2 Windows 10 手动配置

在 PowerShell 中执行：

```powershell
wsl --update
wsl --shutdown
```

创建 `%USERPROFILE%\.wslconfig` 文件：

```ini
[wsl2]
guiApplications=true
memory=4GB
processors=2
```

### 3.3 验证图形显示

```bash
sudo apt install -y x11-apps
xeyes    # 显示跟随鼠标的眼睛
xclock   # 显示时钟
```

---

## 四、工具链切换脚本

### 4.1 创建脚本

在 WSL 中执行：

```bash
cat > ~/toolchain-switch.sh << 'EOF'
#!/bin/bash

# ARM 交叉编译工具链
function arm-toolchain() {
    export PATH="/opt/toolchain/aarch64/bin:$PATH"
    export QMAKE=/opt/toolchain/aarch64/bin/qmake
    export SYSROOT=/opt/toolchain/aarch64/aarch64-linux-gnu/sysroot
    echo "✅ Switched to ARM cross-compilation toolchain"
    qmake --version
}

# WSL 原生编译工具链 (Qt5)
function wsl-toolchain() {
    # 清除ARM工具链路径
    export PATH=$(echo $PATH | tr ':' '\n' | grep -v "/opt/toolchain" | tr '\n' ':')
    # 选择Qt5
    export QT_SELECT=5
    export QMAKE=/usr/lib/qt5/bin/qmake
    export SYSROOT=""
    echo "✅ Switched to WSL native toolchain (Qt5)"
    qmake --version
}
EOF

chmod +x ~/toolchain-switch.sh
```

### 4.2 使用方法

```bash
# 加载脚本
source ~/toolchain-switch.sh

# 切换到 ARM 工具链（交叉编译）
arm-toolchain

# 切换到 WSL 原生工具链（Qt5）
wsl-toolchain
```

### 4.3 验证工具链

```bash
# 查看当前 qmake 版本
qmake --version

# ARM 工具链输出示例：
# QMake version 3.1
# Using Qt version 5.15.13 in /opt/toolchain/aarch64/aarch64-linux-gnu/sysroot/opt/Qt/5.15.13/aarch64

# WSL 原生工具链输出示例：
# QMake version 3.1
# Using Qt version 5.15.13 in /usr/lib/x86_64-linux-gnu
```

---

## 五、构建步骤

### 5.1 编译单个模块（以 dpu_bridge 为例）

```bash
# 1. 切换到 WSL 原生工具链
source ~/toolchain-switch.sh
wsl-toolchain

# 2. 进入源码目录
cd /mnt/f/Temp/boatLight/遥控资料/acc20/acc20_system/dpu_bridge

# 3. 创建构建目录并清理旧文件
rm -rf Wsl_build
mkdir Wsl_build && cd Wsl_build

# 4. 运行 qmake 生成 Makefile
$QMAKE ../dpu_bridge.pro

# 5. 编译
make -j$(nproc)

# 6. 运行
./DpuBridge
```

### 5.2 编译所有模块

```bash
cd /mnt/f/Temp/boatLight/遥控资料/acc20/acc20_system

# 编译 dpu_bridge
cd dpu_bridge && mkdir -p Wsl_build && cd Wsl_build
$QMAKE ../dpu_bridge.pro && make -j$(nproc)
cd ../..

# 编译 dpu_ecr
cd dpu_ecr && mkdir -p Wsl_build && cd Wsl_build
$QMAKE ../dpu_ecr.pro && make -j$(nproc)
cd ../..

# 编译 dpu_ltu
cd ../dpu_ltu && mkdir -p Wsl_build && cd Wsl_build
$QMAKE ../dpu_ltu.pro && make -j$(nproc)
```

### 5.3 编译测试框架

```bash
cd /mnt/f/Temp/boatLight/遥控资料/acc20/acc20_system/system_test
mkdir -p Wsl_build && cd Wsl_build
$QMAKE ../system_test.pro
make -j$(nproc)
./system_test
```

---

## 六、CAN 总线测试环境配置

### 6.1 创建虚拟 CAN 接口

```bash
# 加载 vcan 内核模块
sudo modprobe vcan

# 创建虚拟 CAN 接口
sudo ip link add dev vcan0 type vcan
sudo ip link add dev vcan1 type vcan

# 启用接口
sudo ip link set up vcan0
sudo ip link set up vcan1

# 验证
ip link show vcan0
ip link show vcan1
```

### 6.2 CAN 总线监控

```bash
# 监控 vcan0
candump vcan0

# 或使用详细格式
candump vcan0 -td -c
```

### 6.3 发送测试 CAN 帧

```bash
# 发送心跳帧 (源节点0x0A，目标广播)
cansend vcan0 60060FFF#0A01010000000000

# 发送车钟数据帧
cansend vcan0 800A0FFF#4802010100000000
```

---

## 七、常见问题

### 7.1 qmake5 命令不存在

**问题**：执行 `qmake5` 报错 "Command 'qmake5' not found"

**原因**：Ubuntu 中 Qt5 的 qmake 不叫 `qmake5`

**解决**：使用以下任一方法：

```bash
# 方法1：使用环境变量
export QT_SELECT=5
qmake ../xxx.pro

# 方法2：直接使用路径
/usr/lib/qt5/bin/qmake ../xxx.pro

# 方法3：使用脚本中的 $QMAKE 变量
source ~/toolchain-switch.sh
wsl-toolchain
$QMAKE ../xxx.pro
```

### 7.2 Unknown module(s) in QT: serialbus serialport

**问题**：编译时报错 "Unknown module(s) in QT: serialbus serialport"

**原因**：未安装 Qt SerialBus 模块

**解决**：

```bash
sudo apt install -y libqt5serialbus5-dev libqt5serialport5-dev
```

### 7.3 vcan 接口不存在

**问题**：`ip link show vcan0` 报错 "Device "vcan0" does not exist"

**解决**：

```bash
sudo modprobe vcan
sudo ip link add dev vcan0 type vcan
sudo ip link set up vcan0
```

### 7.4 切换工具链后编译失败

**问题**：切换工具链后 Makefile 与当前工具链不匹配

**解决**：必须重新生成 Makefile：

```bash
rm -rf Wsl_build
mkdir Wsl_build && cd Wsl_build
$QMAKE ../xxx.pro
make -j$(nproc)
```

---

## 八、工具链对比

| 项目 | ARM 交叉编译 | WSL 原生编译 |
|------|-------------|-------------|
| 目标平台 | ARM 嵌入式板卡 | WSL Ubuntu |
| qmake 路径 | `/opt/toolchain/.../qmake` | `/usr/lib/qt5/bin/qmake` |
| 切换命令 | `arm-toolchain` | `wsl-toolchain` |
| Qt 版本 | Qt 5.15.13 | Qt 5.15.13 |
| 输出目录 | `Win_build/` | `Wsl_build/` |
| 运行平台 | ARM Linux | x86_64 Linux |
