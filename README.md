# RA6M5 Multimodal Touch and Posture Interaction Terminal

本项目基于瑞萨 RA6M5 开发板设计了一款多模态触控姿态交互终端。系统集成 MPU6050 姿态传感器、双舵机云台、铜箔触摸面板、振动马达、LED 状态提示和串口终端显示，实现“触控输入—姿态感知—执行控制—反馈提示”的交互闭环。

## 功能特点

- 基于 RA6M5 的多外设协同控制
- MPU6050 姿态传感器数据读取
- 双 SG90 舵机二维运动控制
- 铜箔触摸面板输入
- 振动马达与 LED 状态反馈
- 串口菜单显示与手动调试

## 系统组成

- 主控平台：Renesas RA6M5
- 姿态传感器：MPU6050
- 执行机构：双 SG90 舵机云台
- 交互输入：铜箔触摸面板
- 反馈模块：振动马达、LED、串口终端

## 引脚分配

| 模块 | 引脚 |
|---|---|
| MPU6050 SCL | P112 |
| MPU6050 SDA | P113 |
| Yaw 舵机 | P208 |
| Pitch 舵机 | P210 |
| 振动马达 IN | P205 |
| CENTER 铜箔 | P109 |
| AUTO 铜箔 | P110 |
| TILT 铜箔 | P114 |
| VIB 铜箔 | P115 |
| UART RX/TX | P301 / P302 |

## 使用说明

1. 使用 e2 studio 打开 RA6M5 工程。
2. 根据 `config/configuration.xml` 配置 FSP。
3. 将 `src/hal_entry.c` 作为主逻辑文件。
4. 编译生成 `.srec` 文件。
5. 使用 Renesas Flash Programmer 烧录到 RA6M5 开发板。
6. 通过串口终端或铜箔触摸面板进行功能演示。

## 开源说明

本项目用于嵌入式竞赛作品展示与学习交流。