# Build firmware ME4169 (ATmega8A, 16 MHz) bằng avr-gcc, không cần Microchip Studio.
#   make            -> Code/Debug/Code.hex             (cấu hình mô phỏng Proteus, CPR 120)
#   make n20        -> Code/Hardware_N20/Code_N20.hex  (cấu hình động cơ N20 thật, CPR 1400)
#   make n20_88p    -> Code/Hardware_N20_88P/Code_N20_88P.hex (N20, chip ATmega88P/88PA)
#   make flash      -> nạp bản N20 bằng avrdude (mặc định USBasp)
#   make fuses      -> ghi fuse lfuse=0x3F hfuse=0xC9 (thạch anh ngoài 16 MHz, BOD 4,0 V)
#   make clean
MCU        ?= atmega8a
CC         := avr-gcc
OBJCOPY    ?= avr-objcopy
SIZE       ?= avr-size
AVRDUDE    ?= avrdude
PROGRAMMER ?= usbasp
PORT       ?= usb

SRC_DIR := Code
SRCS    := motor.c encoder.c pid.c twi.c lcd1602.c main.c UART.c
CFLAGS   = -mmcu=$(MCU) -O1 -std=gnu99 -Wall -Wextra -Werror -DDEBUG -g2 \
           -funsigned-char -funsigned-bitfields -fpack-struct -fshort-enums \
           -ffunction-sections -fdata-sections
LDFLAGS  = -mmcu=$(MCU) -Wl,--gc-sections

.PHONY: all proteus n20 n20_88p flash fuses clean
all: proteus

proteus: $(SRC_DIR)/Debug/Code.hex
n20:     $(SRC_DIR)/Hardware_N20/Code_N20.hex
n20_88p: MCU := atmega88p
n20_88p: $(SRC_DIR)/Hardware_N20_88P/Code_N20_88P.hex

build/proteus/%.o: $(SRC_DIR)/%.c $(wildcard $(SRC_DIR)/*.h) | build/proteus
	$(CC) $(CFLAGS) -c $< -o $@
build/n20/%.o: $(SRC_DIR)/%.c $(wildcard $(SRC_DIR)/*.h) | build/n20
	$(CC) $(CFLAGS) -DHARDWARE_N20 -c $< -o $@
build/n20_88p/%.o: $(SRC_DIR)/%.c $(wildcard $(SRC_DIR)/*.h) | build/n20_88p
	$(CC) $(CFLAGS) -DHARDWARE_N20 -c $< -o $@
build/proteus build/n20 build/n20_88p:
	mkdir -p $@

$(SRC_DIR)/Debug/Code.elf: $(addprefix build/proteus/,$(SRCS:.c=.o))
	mkdir -p $(dir $@)
	$(CC) $(LDFLAGS) $^ -o $@
$(SRC_DIR)/Hardware_N20/Code_N20.elf: $(addprefix build/n20/,$(SRCS:.c=.o))
	mkdir -p $(dir $@)
	$(CC) $(LDFLAGS) $^ -o $@

$(SRC_DIR)/Hardware_N20_88P/Code_N20_88P.elf: $(addprefix build/n20_88p/,$(SRCS:.c=.o))
	mkdir -p $(dir $@)
	$(CC) $(LDFLAGS) $^ -o $@

%.hex: %.elf
	$(OBJCOPY) -O ihex -R .eeprom $< $@
	$(SIZE) $<

flash: n20
	$(AVRDUDE) -c $(PROGRAMMER) -P $(PORT) -p m8 -U flash:w:$(SRC_DIR)/Hardware_N20/Code_N20.hex:i
fuses:
	$(AVRDUDE) -c $(PROGRAMMER) -P $(PORT) -p m8 -U lfuse:w:0x3F:m -U hfuse:w:0xC9:m

clean:
	rm -rf build
