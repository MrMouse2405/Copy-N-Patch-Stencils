# Variables for compiler and flags
CC = clang++
CFLAGS = -O3 -fno-pic -mcmodel=medium

# Target: The object file you want to create
TARGET = stencils.o

# Default rule
all: $(TARGET)

# Rule to compile the .c file into a .o file
$(TARGET): stencils.cpp
	$(CC) $(CFLAGS) -c stencils.cpp -o $(TARGET)

dbgdump:
	objdump -dw -Mintel,x86-64 --visualize-jumps=color $(TARGET)

dump:
	# Extracts the .text section and prints only the hex bytes, one per line
	objcopy -O binary --only-section=.text $(TARGET) /dev/stdout | hexdump -v -e '1/1 "%02x\n"'

fdump:
	objdump -dw -Mintel,x86-64 --disassemble --reloc $(TARGET)

# Clean rule to remove the compiled file
clean:
	rm -f $(TARGET)

.PHONY: all dbgdump dump fdump clean
