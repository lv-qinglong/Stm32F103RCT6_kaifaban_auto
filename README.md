# 舒适屋 ComfortNest

基于 **STM32F103RCT6** 开发板的居家温湿度舒适监测仪。

面向客厅/卧室桌面日常使用：实时温湿度、体感评分、生活化建议、超限提醒、今日统计、可调阈值与时钟。

## 快速验证

烧录文件：

- [`release/comfortnest.hex`](release/comfortnest.hex)（推荐，STM32CubeProgrammer / ST-Link Utility）
- [`release/comfortnest.bin`](release/comfortnest.bin)（地址 `0x08000000`）

```bash
# 例：st-flash
st-flash write release/comfortnest.bin 0x08000000

# 或 openocd
openocd -f interface/stlink.cfg -f target/stm32f1x.cfg \
  -c "program release/comfortnest.hex verify reset exit"
```

本地重新编译：

```bash
cd firmware
make clean && make
# 产物：firmware/build/comfortnest.hex
```

## 硬件对应（Mini V2.0 / mcudev 系）

仓库创建未包含你提到的 `STM32F103RCT6原理图.pdf`，固件按常见 **STM32F103RCT6 Mini V2.0** 原理图接线实现。若你的板子不同，只需改 `firmware/Core/board_config.h`。

| 功能 | 引脚 | 说明 |
|------|------|------|
| LED0 | PA8 | 低电平点亮，心跳 |
| LED1 | PD2 | 低电平点亮，报警 |
| WK_UP | PA0 | 高电平有效，翻页/回主页 |
| KEY0 | PC1 | 低电平有效，确认/加一 |
| KEY1 | PC13 | 低电平有效，切换项/减一/长按静音 |
| 0.96" OLED SPI | SCL=**PB8**, SDI=**PB9**, A0=**PB12**, CS=**PB13** | 七针；RESET 可悬空 |
| DHT11 | PA1 | 需外接 DATA→PA1，VCC=3.3V |
| USART1 | PA9/PA10 | 115200 调试日志 |
| RTC | LSE 32.768kHz | 掉电保持（有 VBAT 时） |

## 产品功能

1. **主页**：大号温度/湿度、体感状态、舒适评分条、时钟  
2. **生活建议**：根据温湿度给出开窗/加湿/添衣等建议  
3. **今日统计**：最高/最低/平均温湿度（按自然日滚动）  
4. **报警阈值**：自定义温湿度上下限与开关  
5. **时钟设置**：年/月/日/时/分/秒  
6. **系统设置**：息屏时间、夜间对比度、静音时长、保存  

细节见 [`docs/USER_GUIDE.md`](docs/USER_GUIDE.md)。

## 按键习惯

| 操作 | 效果 |
|------|------|
| WK_UP 短按 | 下一页；编辑中则退出编辑 |
| WK_UP 长按 | 回到主页 |
| KEY0 短按 | 确认 / 进入编辑 / 数值 +1 |
| KEY0 长按 | 保存设置 |
| KEY1 短按 | 光标下移 / 数值 -1 / 上一页 |
| KEY1 长按 | 静音报警一段时间 |
| 任意键 | 唤醒息屏 |

## 工程结构

```
firmware/
  App/          产品逻辑（舒适算法、UI）
  Drivers/      OLED / DHT11 / RTC / KEY / LED / Flash 存储
  Fonts/        ASCII + 中文点阵
  Core/         时钟、板级引脚、系统调用
  Startup/      启动文件
  Linker/       链接脚本（末尾 2KB 配置区）
release/        可直接烧录的 hex/bin
```
