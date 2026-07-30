# ACC20 分布式主机遥控系统 构建指南

## 概述

本文档描述 ACC20 系统的构建环境配置，包括：

- **ARM 交叉编译**：生成嵌入式板卡运行的二进制
- **WSL 原生编译**：生成 WSL 中运行的二进制（用于开发调试）

---

## 一、环境要求

### 推荐的一次性全工程构建

根目录现提供 `acc20_system.pro`，会先构建 `acc20_common` 静态库，再按
ESU、RPMU、MEI、DGU、LTU、LCP、ECR、ACP 和系统测试的顺序构建：

推荐直接使用带环境自检的脚本。它会自动定位 Qt 5 `qmake`、创建影子构建目录，
并先构建公共库再构建所有节点：

```bash
cd /mnt/f/Temp/boatLight/acc20/acc20_system
./build_wsl.sh
```

也可以指定输出目录或 qmake：

```bash
ACC20_QMAKE=/usr/lib/qt5/bin/qmake ./build_wsl.sh /tmp/acc20-build
```

所有 DPU 都支持 `--config /absolute/path/node.ini`；未指定时依次查找
`/opt/acc20/etc`、程序目录、程序目录的 `../etc` 和当前工作目录。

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

**注意**：先执行 `command -v qmake && qmake -v` 确认命令存在且使用 Qt 5。
不要在未设置变量时执行 `$QMAKE project.pro`；变量为空时 Shell 会尝试直接执行
`.pro` 文件，从而出现 `QT: command not found`、`$$PWD` 被展开为进程号等误导性报错。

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
# 首次构建：生成统一影子工程并构建全部依赖
cd /mnt/f/Temp/boatLight/acc20/acc20_system
./build_wsl.sh

# 后续只增量构建 common + dpu_bridge
cd Wsl_build
make sub-dpu_bridge-dpu_bridge-pro -j"$(nproc)"

# 运行
./dpu_bridge/DpuBridge
```

`dpu_bridge` 依赖 `acc20_common`。根工程会优先链接公共静态库；如果确实在
`dpu_bridge/Wsl_build` 中单独运行 qmake，工程会检测库是否存在，不存在时自动把公共
源码加入本目标。仍建议使用根工程，以缩短多个 DPU 的重复编译时间。

### 5.2 编译所有模块

```bash
cd /mnt/f/Temp/boatLight/acc20/acc20_system
./build_wsl.sh
```

### 5.3 编译测试框架

```bash
cd /mnt/f/Temp/boatLight/acc20/acc20_system
./build_wsl.sh
cd system_test
../Wsl_build/system_test/SystemTest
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

# 方法3：使用脚本中的 QMAKE 变量（为空时立即报错）
source ~/toolchain-switch.sh
wsl-toolchain
"${QMAKE:?请先执行 wsl-toolchain}" ../xxx.pro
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
"${QMAKE:?请先选择工具链}" ../xxx.pro
make -j$(nproc)
```

---

## 八、工具链对比

| 项目 | ARM 交叉编译 | WSL 原生编译 |
|------|-------------|-------------|
| 目标平台 | ARM 嵌入式板卡 | WSL Ubuntu |
| qmake 路径 | `/opt/toolchain/.../qmake` | `/usr/lib/qt5/bin/qmake` |
| 切换命令 | `arm-toolchain` | `wsl-toolchain` |
| Qt 版本 | Qt 5.12.12 | Qt 5.15.13 |
| 输出目录 | `Win_build/` | `Wsl_build/` |
| 运行平台 | ARM Linux | x86_64 Linux |

---

## 九、2026-07-27 夜间构建与部署问题解决记录

本次排障贯通了 `.pro` 解析、公共模块链接、交叉编译产物识别和 ARM 板运行环境。
以下记录可作为后续其他 DPU 的构建与部署基线。

### 9.1 `.pro` 文件被 Shell 误执行

**现象**：

```text
../dpu_bridge.pro: line 2: QT: command not found
$'\r': command not found
syntax error near unexpected token `release,'
156PWD: command not found
```

**原因**：当前 Shell 中 `QMAKE` 变量为空，执行 `$QMAKE ../dpu_bridge.pro` 后，
Shell 实际上直接执行了 `.pro` 文件。`QT +=`、`CONFIG(...)` 是 qmake 语法，
不是 Shell 命令；`$$PWD` 还会被 Shell 解释为“进程号 + PWD”。
`$'\r'` 是此误执行的连带现象，并不表示 qmake 无法读取该文件。

**解决**：

```bash
# WSL 本机构建
/usr/lib/qt5/bin/qmake ../dpu_bridge.pro

# ARM 交叉编译
/opt/toolchain/aarch64/bin/qmake ../dpu_bridge.pro

# 使用变量时强制检查，禁止空变量继续执行
"${QMAKE:?请先选择工具链}" ../dpu_bridge.pro
```

推荐从根目录使用自动检测脚本：

```bash
cd /mnt/f/Temp/boatLight/acc20/acc20_system
./build_wsl.sh
```

### 9.2 单节点构建找不到 `libacc20_common`

**现象**：

```text
aarch64-linux-gnu/bin/ld: cannot find -lacc20_common
collect2: error: ld returned 1 exit status
```

**原因**：在 `dpu_bridge/Wsl_build` 中孤立构建时，原链接路径被解析为
`dpu_bridge/common`，但根工程生成的公共静态库位于根影子构建目录的
`common` 子目录，因此链接器找不到 `libacc20_common.a`。

**工程修复**：

- 根工程构建时仍优先链接 `acc20_common` 静态库；
- 单节点独立运行 qmake 时，如果静态库不存在，自动将公共源码加入本目标；
- 公共源码清单集中在 `common/acc20_common_sources.pri`，避免多套清单漂移；
- 所有 DPU 和 SystemTest 均使用 `common/acc20_common_link.pri` 处理链接或回退。

独立构建时 qmake 应输出：

```text
Project MESSAGE: acc20_common library not found; using standalone source fallback
```

重新生成 Makefile 后即可编译：

```bash
cd /mnt/f/Temp/boatLight/acc20/acc20_system/dpu_bridge/Wsl_build
qmake ../dpu_bridge.pro
make -j8
```

### 9.3 ARM 程序不能直接在 WSL 运行

**现象**：

```text
./DpuBridge: cannot execute binary file: Exec format error
```

**原因**：`/opt/toolchain/aarch64/bin/qmake` 调用 `aarch64-linux-gnu-g++`，
生成 ARM aarch64 程序；WSL 主机是 x86_64，不能直接执行 ARM 指令。
`make -v` 显示 x86_64 是正常的，因为 make 是运行在编译主机上的调度工具，
目标架构由 qmake、mkspec 和编译器决定。

检查产物：

```bash
file DpuBridge
```

两类目标必须使用不同构建目录，禁止混用对象文件：

```bash
# WSL x86_64 调试版本
mkdir -p Wsl_native_build
cd Wsl_native_build
/usr/lib/qt5/bin/qmake ../dpu_bridge.pro
make -j8
./DpuBridge

# ARM64 板载版本
mkdir -p arm_build
cd arm_build
/opt/toolchain/aarch64/bin/qmake ../dpu_bridge.pro
make -j8
# 该产物复制到 ARM64 板运行
```

### 9.4 ARM 板执行权限与 Qt 动态库路径

**现象一**：

```text
./DpuBridge: Permission denied
```

**原因与解决**：`adb push` 后文件没有执行权限，在板端执行：

```sh
chmod 755 /root/AChmi/DpuBridge
```

**现象二**：

```text
error while loading shared libraries:
libQt5Widgets.so.5: cannot open shared object file
```

**原因**：Qt 库实际存在，但不在动态加载器默认搜索路径中。现场确认：

- Qt Widgets、Gui、Core、SerialPort：`/root/AChmi/lib`
- Qt SerialBus：`/usr/yztiot/qt/lib`
- Qt 平台插件：`/root/AChmi/plugins/platforms`

板端启动环境：

```sh
cd /root/AChmi
export LD_LIBRARY_PATH=/root/AChmi/lib:/usr/yztiot/qt/lib:${LD_LIBRARY_PATH}
export QT_QPA_PLATFORM_PLUGIN_PATH=/root/AChmi/plugins/platforms
export QT_QPA_PLATFORM=linuxfb:fb=/dev/fb0

ldd ./DpuBridge | grep "not found"
./DpuBridge --config /root/AChmi/bridge_config.ini
```

若 `ldd` 没有输出 `not found`，说明动态库依赖完整。配置文件可在 PC 端上传：

```powershell
adb push ..\bridge_config.ini /root/AChmi/bridge_config.ini
```

### 9.5 本次验证结论

- WSL Qt 5.15.13 独立构建成功，产物为 x86-64 ELF；
- ARM Qt 5.12.12 交叉构建成功，产物为 ARM aarch64 ELF；
- ARM 独立构建不再依赖预先存在的 `libacc20_common.a`；
- 板端加入两个 Qt 库目录后，`ldd` 可解析全部 Qt 依赖；
- 根工程公共库、8 个 DPU 和 SystemTest 构建保持成功；
- 7 组共 45 个 QtTest 用例全部通过。
