CC = gcc
CFLAGS = -Wall -Wextra -O2 -I..
LDFLAGS = -lssl -lcrypto

SRC = ../tpm_sim_core.c ../tpm_commands.c
OBJ = $(SRC:../%.c=build/%.o)
TEST_SRC = main.c
TEST_OBJ = build/main.o
TEST_TARGET = build/test_tpm_sim

build:
	mkdir -p build

$(OBJ): build/%.o: ../%.c | build
	$(CC) $(CFLAGS) -c $< -o $@

$(TEST_OBJ): main.c | build
	$(CC) $(CFLAGS) -c $< -o $@

$(TEST_TARGET): $(OBJ) $(TEST_OBJ)
	$(CC) $(CFLAGS) $(OBJ) $(TEST_OBJ) -o $(TEST_TARGET) $(LDFLAGS)

all: $(TEST_TARGET)

clean:
	rm -rf build

.PHONY: all clean build