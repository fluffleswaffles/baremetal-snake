MCU = cortex-m3
CPU = -mcpu=$(MCU) -mthumb

SRCS = main.c system_stm32f1xx.c startup_stm32f103.s

TARGET = firmware

CFLAGS = $(CPU) -O2 -Wall -Wextra -ffreestanding -nostdlib -nostartfiles

LDFLAGS = -T stm32f103c8t6.ld -Wl,--gc-sections $(CPU)

all: $(TARGET).bin

$(TARGET).elf: $(SRCS)
	arm-none-eabi-gcc $(CFLAGS) $(SRCS) $(LDFLAGS) -o $@ -lc -lgcc

$(TARGET).bin: $(TARGET).elf
	arm-none-eabi-objcopy -O binary $< $@

flash: $(TARGET).bin
	st-flash write $(TARGET).bin 0x8000000

clean:
	rm -f *.elf *.bin *.o
