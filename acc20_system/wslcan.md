下面是可以直接保存为 wsl2-vcan.md 的内容：

markdown

# 在 WSL2 中启用 vcan 虚拟 CAN 设备

本文档记录在 WSL2 中，通过自编译内核启用 `vcan` 虚拟 CAN 设备的完整流程。

***

## 1. 准备源码和编译环境

```shellscript
git clone https://github.com/microsoft/WSL2-Linux-Kernel.git
cd WSL2-Linux-Kernel
```

### 1.1 解压内核源码

假设 zip 已经放在 WSL 的家目录或可访问位置：

\##虚拟CAN设备的建立及内核编译

```bash

cd ~  
unzip "WSL2-Linux-Kernel-linux-msft-wsl-6.18.y (1).zip"  
mv WSL2-Linux-Kernel-linux-msft-wsl-6.18.y WSL2-Linux-Kernel  
cd WSL2-Linux-Kernel  
1.2 安装编译依赖（只需一次）
bash
sudo apt update  
sudo apt install -y \
  build-essential flex bison libssl-dev libelf-dev bc \
  dwarves libncurses-dev  
2. 使用默认配置并开启 CAN / vcan
2.1 复制微软默认 WSL 配置
bash
cd ~/WSL2-Linux-Kernel  
cp Microsoft/config-wsl .config  
2.2 打开配置界面
bash
make menuconfig  
2.3 启用 CAN 子系统
在 menuconfig 中依次：

进入：Networking support --->
找到：CAN bus subsystem support (CAN)
将以下选项设为 内建（[*] 或 <*>）：

CAN bus subsystem support (CAN) → [*]
Raw CAN Protocol (raw access with CAN-ID filtering) → [*]
（其余 Broadcast Manager / Gateway / J1939 / ISO 15765-2 可根据需要设为 [*] 或 <M>）
2.4 启用 vcan 驱动
在 menuconfig 里：

按 / 进入搜索，输入：

text
vcan  
回车后在搜索结果中选择：

text
(1) -> Virtual Local CAN Interface (vcan) (CAN_VCAN [=m])  
按 1 然后回车，跳转到所在菜单。

路径为：

text
Device Drivers  
  -> Network device support (NETDEVICES [=y])  
    -> CAN Device Drivers (CAN_DEV [=m])  
修改：

在 Device Drivers 里，将
CAN Device Drivers (CAN_DEV [=m]) 改为 <*>（变成 [=y]）。

进入 CAN Device Drivers --->，找到：

text
Virtual Local CAN Interface (vcan)  
将其从 <M> 改为 <*>（内建）。

连续 Exit 退出所有菜单，最后提示：

text
Do you wish to save your new kernel configuration?  
选择 Yes 保存。

3. 编译内核并配置 WSL 使用
3.1 编译内核
bash
cd ~/WSL2-Linux-Kernel  
make -j$(nproc)  
完成后确认生成的内核镜像：

bash
ls arch/x86/boot/bzImage  
应能看到 bzImage 文件。

3.2 拷贝内核到 Windows 文件系统
bash
mkdir -p /mnt/c/wsl-kernel  
cp arch/x86/boot/bzImage /mnt/c/wsl-kernel/bzImage-vcan  
3.3 配置 .wslconfig
在 Windows 中：

打开或新建文件：

text
C:\Users\<你的 Windows 用户名>\.wslconfig  
写入内容（如果已有其他配置，保持并追加 kernel= 行即可）：

ini
[wsl2]  
kernel=C:\\wsl-kernel\\bzImage-vcan  
在 PowerShell 或 CMD 中执行：

powershell
wsl --shutdown  
重新打开 WSL 发行版（Ubuntu 等）。

可用以下命令确认内核正常启动：

bash
uname -r  
看到版本号且系统正常工作即可。

4. 创建并测试 vcan0 设备
4.1 创建 vcan0 接口
在 WSL 内：

bash
sudo ip link add dev vcan0 type vcan  
sudo ip link set vcan0 up  
ip link show vcan0  
若能看到 vcan0: <NOARP,UP,LOWER_UP> ...，说明接口已开启。

4.2 使用 can-utils 测试（可选）
安装工具：

bash
sudo apt install -y can-utils  
开两个终端窗口：

终端 1：监听

bash
candump vcan0  
终端 2：发送一帧数据

bash
cansend vcan0 123#DEADBEEF  
若终端 1 能收到对应的 CAN 帧输出，则说明 vcan 工作正常。

5. 常用命令速查
bash
# 查看当前内核版本  
uname -r  

# 创建 vcan0  
sudo ip link add dev vcan0 type vcan  

# 启动 vcan0  
sudo ip link set vcan0 up  

# 查看 vcan0 状态  
ip link show vcan0  

# 监听 vcan0（需要 can-utils）  
candump vcan0  

# 发送一帧 CAN 报文  
cansend vcan0 123#DEADBEEF  
```

\##虚拟CAN设备的建立及内核编译

\###虚拟CAN设备的建立及内核编译

```
bash
```

`zcat /proc/config.gz | grep CAN_VCAN || echo "no CAN_VCAN in running kernel"   uname -a   `     &#x20;

如果这里还是显示：

```
text
```

`# CONFIG_CAN_VCAN is not set   `     &#x20;

说明你刚才改 `menuconfig` / 重新编译的内核并没有被 WSL 用上，或者当时保存配置没成功。那接下来要做的是：

1. 回到源码目录（把路径改成你自己的）：
   ```
   bash
   ```
   `cd ~/WSL2-Linux-Kernel   make menuconfig   `     &#x20;
2. 在菜单里再确认一遍路径和选项：
   - `Device Drivers ->`
     - `Network device support ->`
       - `CAN Device Drivers ->`
         - 把 `Virtual Local CAN Interface (vcan)` 设为 `[*]`（按空格直到变成 `*`）。
   - 退出时一定选 **Save**。
3. 重新编译并覆盖：
   ```
   bash
   ```
   `make -j$(nproc)   cp arch/x86/boot/bzImage /mnt/c/wsl-kernel/bzImage-vcan   `     &#x20;
4. 在 PowerShell：
   ```
   powershell
   ```
   `wsl --shutdown   wsl   `     &#x20;
5. 回来再确认：
   ```
   bash
   ```
   `zcat /proc/config.gz | grep CAN_VCAN   `     &#x20;

   必须看到：
   ```
   text
   ```
   `CONFIG_CAN_VCAN=y   `     &#x20;
6. 再执行：
   ```
   bash
   ```
   `sudo ip link add dev vcan0 type vcan   sudo ip link set vcan0 up   ip link show vcan0   `     &#x20;

先把第一个命令 `zcat /proc/config.gz | grep CAN_VCAN ...` 和 `uname -a` 的结果发给我，我可以确定你现在到底是不是已经在用新内核。
