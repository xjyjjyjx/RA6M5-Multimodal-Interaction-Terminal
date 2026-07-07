# 引脚分配说明

## 1. 串口通信

SCI2 UART：

- TXD2 -> P302
- RXD2 -> P301
- 波特率：115200 bps，8N1

## 2. MPU6050 姿态传感器

- SCL -> P112
- SDA -> P113
- VCC -> 3.3V
- GND -> GND
- AD0 -> GND
- I2C 地址：0x68

## 3. 双舵机云台

- Yaw 左右舵机信号线 -> P208
- Pitch 上下舵机信号线 -> P210
- 舵机 VCC -> 外部 5V
- 舵机 GND -> 系统共地

## 4. 振动马达模块

- IN -> P205
- VCC -> 3.3V 或外部 5V
- GND -> GND

## 5. 铜箔触摸面板

- CENTER -> P109
- AUTO -> P110
- TILT -> P114
- VIB -> P115
- 公共触摸 GND 片 -> GND

## 6. LED 状态提示

- 板载 LED -> P400
- 低电平点亮