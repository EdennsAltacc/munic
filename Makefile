NASM = nasm
CC = x86_64-elf-gcc
LD = x86_64-elf-ld

CFLAGS = -ffreestanding -O2 -mno-red-zone -mno-sse -c
LDFLAGS = -T $(SRC_DIR)/linker.ld

SRC_DIR = src
BUILD_DIR = build

OBJS = $(BUILD_DIR)/kernel.o \
       $(BUILD_DIR)/stdio.o \
       $(BUILD_DIR)/interrupts.o

all: $(BUILD_DIR)/os-image.bin

$(BUILD_DIR)/boot.bin: $(SRC_DIR)/boot.asm $(SRC_DIR)/gdt64.asm
	mkdir -p $(BUILD_DIR)
	$(NASM) -f bin $(SRC_DIR)/boot.asm -o $(BUILD_DIR)/boot.bin

$(BUILD_DIR)/interrupts.o: $(SRC_DIR)/interrupts.asm
	mkdir -p $(BUILD_DIR)
	$(NASM) -f elf64 $(SRC_DIR)/interrupts.asm -o $(BUILD_DIR)/interrupts.o

$(BUILD_DIR)/%.o: $(SRC_DIR)/%.c
	mkdir -p $(BUILD_DIR)
	$(CC) $(CFLAGS) $< -o $@

$(BUILD_DIR)/kernel.bin: $(OBJS) $(SRC_DIR)/linker.ld
	$(LD) $(LDFLAGS) $(OBJS) -o $(BUILD_DIR)/kernel.bin

$(BUILD_DIR)/os-image.bin: $(BUILD_DIR)/boot.bin $(BUILD_DIR)/kernel.bin
	cat $(BUILD_DIR)/boot.bin $(BUILD_DIR)/kernel.bin > $(BUILD_DIR)/os-image.bin
	dd if=/dev/zero bs=512 count=32 >> $(BUILD_DIR)/os-image.bin

run: $(BUILD_DIR)/os-image.bin
	qemu-system-x86_64 -drive format=raw,file=$(BUILD_DIR)/os-image.bin

clean:
	rm -rf $(BUILD_DIR)