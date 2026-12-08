# 硬件说明

## 原理图来源说明

任务中提到的 `STM32F103RCT6原理图.pdf` 未随仓库上传。本固件按公开资料中最常见的 **STM32 Mini V2.0 / mcudev STM32F103RCT6 核心板** 引脚实现，该板通常带有：

- 用户 LED ×2（PA8、PD2）
- 按键 WK_UP / KEY0 / KEY1（PA0、PC1、PC13）
- OLED/TFT SPI 座（PB12/13/15 + PC6/PC7）
- CH340 串口、LSE 32.768kHz、可选 W25Q 闪存

若你的板子丝印或走线不同，请对照原理图修改：

`firmware/Core/board_config.h`

## DHT11 接线（板外模块）

| DHT11 | 开发板 |
|-------|--------|
| VCC | 3.3V |
| GND | GND |
| DATA | **PA1** |

采样周期默认 2 秒（DHT11 规格要求间隔 ≥1s）。

## OLED

默认按 **SSD1306 128×64 SPI** 驱动。  
若你的屏是 I2C 四线模块，需要改驱动与引脚（常见 I2C：PB6/PB7）。

## 配置存储

MCU 内部 Flash 最后 2KB（`0x0803F800`）保存：

- 用户阈值 / 息屏 / 静音等配置
- 当日温湿度统计

掉电不丢失。更改设置后请用 KEY0 长按或系统页「确认保存」写入。
