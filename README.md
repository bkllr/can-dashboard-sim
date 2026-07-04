# 车载虚拟仪表盘模拟系统

基于 Linux SocketCAN + Qt6/QML 的车载液晶仪表盘模拟系统。通过虚拟 CAN 总线（vcan0）接收模拟车辆数据，实时渲染到 QML 仪表盘界面。

## 系统架构

- **CAN 模拟器**（纯 C）：模拟 ECU 周期性发送 CAN 帧
- **仪表盘应用**（C++17 / Qt6 / QML）：接收、DBC 解析、实时显示

## 功能特性

- 多场景驾驶模拟（default/city/highway/parking）
- DBC 驱动的 CAN 信号解码
- 实时仪表盘（车速表、转速表、指示灯）
- 信号时序图（类示波器）
- CAN 帧统计（帧率、错误数、总线负载）
- OBD-II 诊断模拟
- CAN 帧录制/回放（ASC 格式）
- 双主题切换（Sport/Eco）
- F12 截图
- DLT 风格日志

## 环境要求

- Ubuntu 22.04+ / Debian 12+
- GCC 11+（C17 / C++17）
- CMake 3.21+
- Qt 6.2+（qt6-base-dev, qt6-declarative-dev）

## 依赖安装

```bash
sudo apt install build-essential cmake qt6-base-dev qt6-declarative-dev \
    qml6-module-qtquick-controls qml6-module-qtquick-layouts \
    qt6-declarative-dev-tools can-utils
```

## 构建

```bash
mkdir build && cd build
cmake ..
make -j$(nproc)
```

## 运行

### 1. 设置虚拟 CAN 接口

```bash
bash scripts/setup_vcan.sh
```

### 2. 启动 CAN 模拟器

```bash
./build/can_simulator/can_simulator --interface vcan0 --scenario default
```

可选场景: `default`, `city`, `highway`, `parking`

### 3. 启动仪表盘

```bash
./build/dashboard/dashboard --interface vcan0 --dbc ./dashboard/dbc/vehicle.dbc --theme sport
```

### 4. 一键演示

```bash
bash scripts/run_demo.sh
```

## CAN 录制/回放

```bash
# 录制
./build/dashboard/dashboard --record can_log.asc

# 回放
./build/can_simulator/can_simulator --replay can_log.asc
```

## 嵌入式部署（EGLFS）

模拟车载嵌入式环境（全屏，无窗口管理器）：

```bash
QT_QPA_PLATFORM=eglfs ./build/dashboard/dashboard
```

## 单元测试

```bash
cd build
ctest --output-on-failure
```

## CAN 协议

- 0x100 (EngineStatus): 车速、转速、水温、油量
- 0x200 (BodyStatus): 转向灯、远光灯、近光灯、ABS、安全带、手刹、车门
- 0x7DF/0x7E8 (OBD-II): 诊断请求/响应

详见 `dashboard/dbc/vehicle.dbc`
