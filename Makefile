CC = gcc
CFLAGS = -Wall -Wextra -O2 -std=c99
LDFLAGS = -lm

# Source files
SOURCES = src/main.c src/grammar.c src/stack.c src/tree.c src/items.c src/parsing_table.c src/slr_parser.c src/lr1_parser.c

# Object files
OBJECTS = $(SOURCES:.c=.o)

# Executable
TARGET = parser

# Default target
all: $(TARGET)

# Build executable
$(TARGET): $(OBJECTS)
	$(CC) $(CFLAGS) -o $(TARGET) $(OBJECTS) $(LDFLAGS)
	@echo "Build complete! Executable: $(TARGET)"

# Compile source files
%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

# Run with sample grammar
run: $(TARGET)
	./$(TARGET) input/grammar1.txt input/input_valid.txt

# Clean
clean:
	rm -f $(OBJECTS) $(TARGET)
	rm -rf output/*
	@echo "Clean complete!"

# Help
help:
	@echo "Available targets:"
	@echo "  make          - Build the parser"
	@echo "  make run      - Build and run with sample input"
	@echo "  make clean    - Remove build artifacts"
	@echo "  make help     - Show this help message"

.PHONY: all run clean help
