###############################################################################
# Makefile for the project Ex08
###############################################################################

## General Flags
PROJECT = Ex08
MCU = atmega32
TARGET = Ex08.elf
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
LDFLAGS +=  -Wl,-Map=Ex08.map


## Intel Hex file production flags
HEX_FLASH_FLAGS = -R .eeprom -R .fuse -R .lock -R .signature

HEX_EEPROM_FLAGS = -j .eeprom
HEX_EEPROM_FLAGS += --set-section-flags=.eeprom="alloc,load"
HEX_EEPROM_FLAGS += --change-section-lma .eeprom=0 --no-change-warnings


## Include Directories
INCLUDES = -I"C:\Users\nhung\Downloads\Microprocessing\FinalProject\Ex08\..\..\..\..\..\..\WinAVR-20100110\bin" -I"C:\Users\nhung\Downloads\Microprocessing\FinalProject\Ex08\..\..\..\..\..\..\WinAVR-20100110\utils\bin" 

## Objects that must be built in order to link
OBJECTS = tick.o buttons.o lcd.o store.o relay.o L8_1_settings.o 

## Objects explicitly added by the user
LINKONLYOBJECTS = 

## Build
all: $(TARGET) Ex08.hex Ex08.eep Ex08.lss## Compile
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

L8_1_settings.o: ../L8_1_settings.c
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
	-rm -rf $(OBJECTS) Ex08.elf dep/* Ex08.hex Ex08.eep Ex08.lss Ex08.map


## Other dependencies
-include $(shell mkdir dep 2>NUL) $(wildcard dep/*)

