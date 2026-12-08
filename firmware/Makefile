TARGET   = comfortnest
BUILD    = build

MCU      = cortex-m3
LDSCRIPT = Linker/STM32F103RCT6.ld

C_SOURCES = \
  Core/system_stm32f103.c \
  Core/syscalls.c \
  Drivers/delay.c \
  Drivers/gpio_util.c \
  Drivers/led.c \
  Drivers/key.c \
  Drivers/usart.c \
  Drivers/dht11.c \
  Drivers/oled.c \
  Drivers/rtc_time.c \
  Drivers/storage.c \
  Fonts/font.c \
  Fonts/font8x16_ascii.c \
  Fonts/font16x16_zh.c \
  App/comfort.c \
  App/ui.c \
  App/main.c

ASM_SOURCES = Startup/startup_stm32f103xb.s

PREFIX = arm-none-eabi-
CC = $(PREFIX)gcc
AS = $(PREFIX)gcc -x assembler-with-cpp
OBJCOPY = $(PREFIX)objcopy
OBJDUMP = $(PREFIX)objdump
SIZE = $(PREFIX)size

INCLUDES = -ICMSIS -ICore -IDrivers -IApp -IFonts

CFLAGS = -mcpu=$(MCU) -mthumb -Wall -Wextra -Wno-unused-parameter \
         -fdata-sections -ffunction-sections -Os -g3 \
         -DSTM32F103xB $(INCLUDES)

ASFLAGS = -mcpu=$(MCU) -mthumb -g3

LDFLAGS = -mcpu=$(MCU) -mthumb -T$(LDSCRIPT) -Wl,--gc-sections \
          -Wl,-Map=$(BUILD)/$(TARGET).map --specs=nano.specs \
          --specs=nosys.specs -lc -lm -lnosys

OBJECTS = $(addprefix $(BUILD)/,$(notdir $(C_SOURCES:.c=.o)))
OBJECTS += $(addprefix $(BUILD)/,$(notdir $(ASM_SOURCES:.s=.o)))

vpath %.c Core Drivers App Fonts
vpath %.s Startup

TEST_SOURCES = \
  Core/system_stm32f103.c \
  Core/syscalls.c \
  Drivers/delay.c \
  Drivers/gpio_util.c \
  Drivers/led.c \
  Drivers/usart.c \
  Drivers/oled.c \
  Fonts/font.c \
  Fonts/font8x16_ascii.c \
  Fonts/font16x16_zh.c \
  App/oled_test_main.c

TEST_OBJECTS = $(addprefix $(BUILD)/test_,$(notdir $(TEST_SOURCES:.c=.o)))
TEST_OBJECTS += $(BUILD)/startup_stm32f103xb.o

.PHONY: all clean hex bin size oled_test

all: $(BUILD)/$(TARGET).elf hex size

oled_test: $(BUILD)/oled_test.elf
	$(OBJCOPY) -O ihex $< $(BUILD)/oled_test.hex
	$(OBJCOPY) -O binary $< $(BUILD)/oled_test.bin
	$(SIZE) --format=berkeley $<
	cp $(BUILD)/oled_test.hex ../release/oled_test.hex
	cp $(BUILD)/oled_test.bin ../release/oled_test.bin

$(BUILD):
	mkdir -p $(BUILD)

$(BUILD)/%.o: %.c | $(BUILD)
	$(CC) $(CFLAGS) -c $< -o $@

$(BUILD)/test_%.o: %.c | $(BUILD)
	$(CC) $(CFLAGS) -c $< -o $@

$(BUILD)/%.o: %.s | $(BUILD)
	$(AS) $(ASFLAGS) -c $< -o $@

$(BUILD)/$(TARGET).elf: $(OBJECTS)
	$(CC) $(OBJECTS) $(LDFLAGS) -o $@

$(BUILD)/oled_test.elf: $(TEST_OBJECTS)
	$(CC) $(TEST_OBJECTS) $(LDFLAGS) -o $@

hex: $(BUILD)/$(TARGET).elf
	$(OBJCOPY) -O ihex $< $(BUILD)/$(TARGET).hex
	$(OBJCOPY) -O binary $< $(BUILD)/$(TARGET).bin

size: $(BUILD)/$(TARGET).elf
	$(SIZE) --format=berkeley $<

clean:
	rm -rf $(BUILD)
