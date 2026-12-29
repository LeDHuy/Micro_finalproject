###############################################################################
# Makefile for the project Ex10
###############################################################################

## General Flags
PROJECT = Ex10
MCU = atmega32
TARGET = Ex10.elf
CC = avr-gcc

CPP = avr-g++

## Options common to compile, link and assembly rules
COMMON = -mmcu=$(MCU)

## Compile options common for all C compilation units.
CFLAGS = $(COMMON)
CFLAGS += -Wall -gdwarf-2 -std=gnu99 -Os -funsigned-char -funsigned-bitfields -fpack-struct -fshort-enums
CFLAGS += -MD -MP -MT $(*F).o -MF dep/$(@F).d 

## Assembly specific flags
ASMFLAGS = $(COMMON)
ASMFLAGS += $(CFLAGS)
ASMFLAGS += -x assembler-with-cpp -Wa,-gdwarf2

## Linker flags
LDFLAGS = $(COMMON)
LDFLAGS +=  -Wl,-Map=Ex10.map


## Intel Hex file production flags
HEX_FLASH_FLAGS = -R .eeprom -R .fuse -R .lock -R .signature

HEX_EEPROM_FLAGS = -j .eeprom
HEX_EEPROM_FLAGS += --set-section-flags=.eeprom="alloc,load"
HEX_EEPROM_FLAGS += --change-section-lma .eeprom=0 --no-change-warnings


## Include Directories
INCLUDES = -I"C:\Users\nhung\Downloads\Microprocessing\FinalProject\Ex10\..\..\..\..\..\..\WinAVR-20100110\bin" -I"C:\Users\nhung\Downloads\Microprocessing\FinalProject\Ex10\..\..\..\..\..\..\WinAVR-20100110\utils\bin" 

## Objects that must be built in order to link
OBJECTS = tick.o buttons.o lcd.o store.o relay.o control.o keypad.o main.o security.o sensors.o stepper.o ui.o 

## Objects explicitly added by the user
LINKONLYOBJECTS = 

## Build
all: $(TARGET) Ex10.hex Ex10.eep Ex10.lss## Compile
tick.o: ../tick.c
	$(CC) $(INCLUDES) $(CFLAGS) -c  $<

buttons.o: ../buttons.c
	$(CC) $(INCLUDES) $(CFLAGS) -c  $<

lcd.o: ../lcd.c
	$(CC) $(INCLUDES) $(CFLAGS) -c  $<

store.o: ../store.c
	$(CC) $(INCLUDES) $(CFLAGS) -c  $<

relay.o: ../relay.c
	$(CC) $(INCLUDES) $(CFLAGS) -c  $<

control.o: ../control.c
	$(CC) $(INCLUDES) $(CFLAGS) -c  $<

keypad.o: ../keypad.c
	$(CC) $(INCLUDES) $(CFLAGS) -c  $<

main.o: ../main.c
	$(CC) $(INCLUDES) $(CFLAGS) -c  $<

security.o: ../security.c
	$(CC) $(INCLUDES) $(CFLAGS) -c  $<

sensors.o: ../sensors.c
	$(CC) $(INCLUDES) $(CFLAGS) -c  $<

stepper.o: ../stepper.c
	$(CC) $(INCLUDES) $(CFLAGS) -c  $<

ui.o: ../ui.c
	$(CC) $(INCLUDES) $(CFLAGS) -c  $<

##Link
$(TARGET): $(OBJECTS)
	 $(CC) $(LDFLAGS) $(OBJECTS) $(LINKONLYOBJECTS) $(LIBDIRS) $(LIBS) -o $(TARGET)

%.hex: $(TARGET)
	avr-objcopy -O ihex $(HEX_FLASH_FLAGS)  $< $@

%.eep: $(TARGET)
	-avr-objcopy $(HEX_EEPROM_FLAGS) -O ihex $< $@ || exit 0

%.lss: $(TARGET)
	avr-objdump -h -S $< > $@

## Clean target
.PHONY: clean
clean:
	-rm -rf $(OBJECTS) Ex10.elf dep/* Ex10.hex Ex10.eep Ex10.lss Ex10.map


## Other dependencies
-include $(shell mkdir dep 2>NUL) $(wildcard dep/*)

