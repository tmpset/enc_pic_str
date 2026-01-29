# Example 1: Simple printf with stdlib
# =============================================================================

CC = clang
TARGET = x86_64-w64-mingw32
OBFUSCATOR = ../../obfuscator/enc_pic_str
CFLAGS = --target=$(TARGET) -I../.. -O2

BUILD_DIR = build
SOURCE = main.c
OBFUSCATED = $(BUILD_DIR)/obfuscated.c
OUTPUT = $(BUILD_DIR)/example1.exe

.PHONY: all clean

all: clean $(OUTPUT)

$(BUILD_DIR):
	@mkdir -p $(BUILD_DIR)

$(OBFUSCATED): $(SOURCE) | $(BUILD_DIR)
	@echo "[*] Obfuscating source..."
	$(OBFUSCATOR) -i $(SOURCE) -o $(OBFUSCATED)

$(OUTPUT): $(OBFUSCATED)
	@echo "[*] Compiling..."
	$(CC) $(OBFUSCATED) $(CFLAGS) -o $(OUTPUT)
	@echo "[+] Success: $(OUTPUT)"

clean:
	@rm -rf $(BUILD_DIR)
