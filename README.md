# STM32 驱动库

这是一个面向 STM32 的模块驱动集合，提供了常见外设的驱动解决方案，包含姿态传感器、遥控器接收机、上位机调参接口等实用模块。

## 模块概览

| 模块 | 说明 | 通信方式 |
|------|------|----------|
| WT901C | 姿态传感器 (IMU/AHRS) | USART DMA + IDLE 空闲中断 |
| CRSF/ELRS | 遥控器接收机 (CRSF/SBUS) | USART DMA + IDLE 空闲中断 |
| VOFA | 上位机调参与数据可视化 | USART DMA + IDLE 空闲中断 |
| PID | 通用 PID 控制器 | 软件算法 |
| Buzzer | 蜂鸣器驱动 (PWM) | 硬件 PWM |
| TM1637 | 数码管驱动 | GPIO 模拟 |
| T1Plus/OpticalFlow | 光流传感器 | USART |

---

## 核心特性

### 1. 统一通信架构

VOFA、WT901C、CRS** 三个模块均采用 **USART DMA + IDLE 空闲中断** 方案：

- **DMA 传输**：减轻 CPU 负担，无需循环轮询
- **空闲中断**：一帧数据接收完成后自动触发，天然适配变长协议
- **双缓冲机制**：避免数据解析时被 DMA 覆盖

这种架构特别适合处理变长数据包（如 CRSF 协议）和多字节帧（如 WT901C 的 11 字节姿态帧），兼具高效与实时性。

### 2. 设备在线状态管理

每个通信模块内部实现了**状态机**来管理设备连接状态：

- **WT901C**：200ms 内未收到有效数据 → 判定离线
- **ELRS/CRSF**：连续丢失超过容忍帧数 → 判定失控 (Failsafe)
- **VOFA**：支持帧接收标志位查询

状态判断逻辑封装为内联函数，便于主循环快速查询：

```c
if (wt901c_is_online()) {
    // 传感器在线，使用有效数据
}

if (elrs_is_connected()) {
    // 遥控器已连接，安全飞行
}
```

### 3. PID 控制器

纯数学实现的通用 PID 核心算法，特性：

- **微分先行 (Derivative on Measurement)**：避免设定值突变引起的输出冲击
- **积分分离**：误差过大时暂停积分累积，防止积分饱和
- **积分限幅 & 输出限幅**：防止控制输出超限
- **死区处理**：小误差时输出置零，减少振荡

### 4. VOFA 上位机调参

支持通过 VOFA+ 软件以 `name:value` 格式发送指令，自动匹配已注册的变量：

```c
// 注册变量
float kp = 1.0f;
vofa_login_name("kp", &kp, TYPE_FLOAT);

// 串口发送数据到上位机
double val = vofa_get_data("kp");
```

上位机发送 `kp:2.5` 即可实时修改 `kp` 值，无需手动解析。

### 5. 遥控器数据处理

RemoteControl 模块在 ELRS 驱动基础上增加了：

- **通道有效性检测**：识别三段开关、按钮、滚轮的合法取值范围
- **突变保护**：检测异常跳变，避免控制输入突变
- **Failsafe 策略**：失控时保持最后值 / 归零 / 自定义

---

## 快速开始

### 硬件接线 (典型配置)

| 模块 | USART | DMA | 备注 |
|------|-------|-----|------|
| WT901C | USART1 | DMA2_Stream5 | 姿态数据输出 100Hz |
| ELRS/CRSF | USART2 | DMA1_Stream5 | 波特率 420000 |
| VOFA | UART8 | DMA1_Stream6 | 波特率 115200 |

### 软件集成

1. **初始化**：在 `main.c` 中调用各模块的 `init` 函数

```c
#include "WT901C.h"
#include "ELRS.h"
#include "VOFA.h"

int main(void) {
    // ... HAL 初始化 ...
    
    wt901c_init();
    elrs_init();
    vofa_init();
    
    while (1) {
        wt901c_analysis_data();
        elrs_analysis_data();
        vofa_analysis_data();
    }
}
```

2. **空闲中断回调**：在 USART 中断服务函数中调用各模块的接收处理

```c
void USART1_IRQHandler(void) {
    if (__HAL_UART_GET_FLAG(&huart1, UART_FLAG_IDLE)) {
        __HAL_UART_CLEAR_IDLEFLAG(&huart1);
        wt901c_receive_data();  // 重启 DMA
    }
    // ... 其他处理 ...
}
```

3. **定时器周期调用**：建议使用 10ms 或 5ms 定时器调用各模块的解析函数

---

## 模块详细说明

### WT901C 姿态传感器

- 输出：加速度 (g)、角速度 (°/s)、角度 (°)、磁场、温度
- 数据校验：CRC 累加和验证
- 在线检测：超时判定 (默认 200ms)

### CRSF/ELRS 遥控器

- 支持协议：CRSF (ELRS) / SBUS
- 刷新率：50 / 150 / 250 Hz 可配置
- 通道数：10 通道 (可扩展)
- Failsafe 策略：可配置保持 / 归零 / 自定义

### VOFA 调参

- 协议：FireWater (冒号分隔 `name:value`)
- 支持类型：int / float / double / bool
- 变量数量：最多 20 个

### PID 控制器

- 积分限幅：默认 ±20
- 输出限幅：默认 ±100
- 死区：默认 0
- 积分分离阈值：运行时可调

---

## 版本信息

- 当前版本：V2.x (各模块独立版本号)
- 更新日期：2026-02

---

## 注意事项

1. 使用 DMA + IDLE 中断时，需在中断回调中**重新启动 DMA 接收**
2. 状态机判定超时时间需根据实际刷新率调整
3. PID 参数需根据具体被控对象调校
