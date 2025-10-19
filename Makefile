# Makefile for imitation printf
# Following glibc structure

CC = gcc
CFLAGS = -Wall -Wextra -std=c11 -g -O0
LDFLAGS =

# Source files
SRCS = printf.c vfprintf-internal.c _itoa.c
OBJS = $(SRCS:.c=.o)

# Test program
TEST_SRC = test.c
TEST_BIN = test

# Default target
all: $(TEST_BIN)

# Build test program
$(TEST_BIN): $(OBJS) $(TEST_SRC)
	$(CC) $(CFLAGS) -o $@ $(OBJS) $(TEST_SRC) $(LDFLAGS)

# Compile source files
%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

# Clean
clean:
	rm -f $(OBJS) $(TEST_BIN)

# Run test
test: $(TEST_BIN)
	./$(TEST_BIN)

.PHONY: all clean test
