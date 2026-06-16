#!/bin/bash
# 设置 vcan 虚拟 CAN 接口
# 在 WSL 中运行此脚本

echo "设置 vcan0 和 vcan1 虚拟 CAN 接口..."

# 加载 vcan 模块
sudo modprobe vcan 2>/dev/null || echo "vcan 模块可能已加载或内核不支持"

# 创建 vcan0 接口
sudo ip link add dev vcan0 type vcan 2>/dev/null || echo "vcan0 已存在"
sudo ip link set up vcan0 2>/dev/null || echo "vcan0 启动失败"

# 创建 vcan1 接口
sudo ip link add dev vcan1 type vcan 2>/dev/null || echo "vcan1 已存在"
sudo ip link set up vcan1 2>/dev/null || echo "vcan1 启动失败"

# 检查接口状态
echo ""
echo "CAN 接口状态:"
ip link show vcan0 2>/dev/null || echo "vcan0 不存在"
ip link show vcan1 2>/dev/null || echo "vcan1 不存在"

echo ""
echo "如果看到 'UNKNOWN' 状态，说明接口已创建成功"
echo "现在可以运行 DPU 程序了"
