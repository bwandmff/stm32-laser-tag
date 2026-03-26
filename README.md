# STM32 激光对抗系统

> 基于 STM32 的真人 CS 激光对抗系统硬件与固件

## 项目概述

使用 STM32 微控制器实现的真人 CS 激光对抗系统，支持红外射击/接收、WiFi 通信、实时反馈。

## 硬件设计

### T-Pro 枪械 (STM32F407)

- **主控**: STM32F407VGT6 (168MHz, 1MB Flash)
- **无线**: ESP-01S WiFi 模块
- **红外**: 5× 940nm IR LED, 38kHz 调制
- **显示**: 0.96" OLED (I2C)
- **反馈**: 蜂鸣器 + 震动马达
- **电池**: 18650 Li-Ion (2000mAh)
- **续航**: ~8小时

### V-Pro 背心 (STM32F103)

- **主控**: STM32F103C8T6 (72MHz, 64KB Flash)
- **无线**: ESP-01S WiFi 模块
- **传感器**: 8× VS1838B 红外接收
- **陀螺仪**: MPU6050 6轴
- **LED**: WS2812B × 16 RGB
- **震动**: 4× 扁平马达
- **电池**: 103450 Li-Po (1500mAh)

## 系统架构

```
游戏服务器 (TCP)
     │
     │ WiFi
     ▼
┌─────────┐   ┌─────────┐
│ T-Pro  │   │ V-Pro  │
│ 枪械   │   │ 背心   │
│(F407) │   │(F103) │
└─────────┘   └─────────┘
```

## 固件结构

```
firmware/
├── gun/           # 枪械固件
│   ├── main.c
│   ├── main.h
│   ├── protocol.c # 通信协议
│   ├── wifi.c    # WiFi通信
│   ├── ir_emitter.c # 红外发射
│   ├── display.c # OLED显示
│   ├── sound.c  # 声音
│   └── vibration.c # 震动
└── vest/         # 背心固件
    ├── main.c
    ├── main.h
    ├── protocol.c
    ├── wifi.c
    ├── ir_receiver.c # 红外接收
    ├── led_strip.c  # RGB LED
    └── vibration.c
```

## 通信协议

| 消息ID | 名称 | 方向 |
|--------|------|------|
| 0x01 | 心跳 | 设备→服务器 |
| 0x02 | 注册 | 设备→服务器 |
| 0x10 | 射击 | 枪→背心 |
| 0x11 | 命中 | 背心→服务器 |
| 0x20 | 游戏开始 | 服务器→设备 |
| 0x21 | 游戏结束 | 服务器→设备 |
| 0x22 | 血量更新 | 服务器→设备 |

## 帧格式

```c
typedef struct {
    uint8_t head;      // 0x55
    uint8_t type;      // 消息类型
    uint8_t len;       // 长度
    uint8_t data[32];  // 数据
    uint8_t crc;       // CRC8
    uint8_t tail;      // 0xAA
} frame_t;
```

## 开发环境

- **IDE**: STM32CubeIDE / Keil MDK
- **固件库**: STM32 HAL
- **烧录**: ST-Link / J-Link

## 编译

```bash
# 使用 STM32CubeIDE 导入
# 或使用 Makefile
make -C firmware/gun
make -C firmware/vest
```

## BOM 成本

| 组件 | 单价(¥) |
|------|----------|
| T-Pro 枪 (BOM) | ~150 |
| V-Pro 背心 (BOM) | ~180 |
| **单套 20人场** | **~10,000** |

## 相关项目

- [tactical-arena](https://github.com/bwandmff/tactical-arena) - ESP32 版本
- [cs-platform](https://github.com/bwandmff/cs-platform) - 游戏服务器 + Web 后台

## License

MIT
