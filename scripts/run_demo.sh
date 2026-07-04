#!/bin/bash
SCRIPT_DIR="$(cd "$(dirname "$0")" && pwd)"
PROJECT_DIR="$(dirname "$SCRIPT_DIR")"
BUILD_DIR="$PROJECT_DIR/build"

# 确保 vcan0 存在
if ! ip link show vcan0 &>/dev/null; then
    echo "Setting up vcan0..."
    bash "$SCRIPT_DIR/setup_vcan.sh"
fi

# 构建（如果需要）
if [ ! -d "$BUILD_DIR" ]; then
    mkdir -p "$BUILD_DIR"
    cd "$BUILD_DIR"
    cmake ..
    make -j$(nproc)
fi

# 启动模拟器（后台）
"$BUILD_DIR/can_simulator/can_simulator" &
SIM_PID=$!
echo "CAN Simulator started (PID: $SIM_PID)"

# 等待模拟器初始化
sleep 1

# 启动仪表盘
"$BUILD_DIR/dashboard/dashboard"

# 退出时清理
kill $SIM_PID 2>/dev/null
echo "Demo stopped."
