CC      := gcc
CFLAGS  := -Wall -Wextra -std=c11 -O2
LDFLAGS := -lm

SIM_DIR := pc_sim
SRC_DIR := src
TARGET  := $(SIM_DIR)/sim_rezervor
SRCS    := $(SIM_DIR)/test_pc.c $(SRC_DIR)/tank_math.c
HDRS    := $(SRC_DIR)/tank_math.h $(SRC_DIR)/tank_config.h

.PHONY: all run clean

all: $(TARGET)

$(TARGET): $(SRCS) $(HDRS)
	@$(CC) $(CFLAGS) $(SRCS) -o $@ $(LDFLAGS)
	@echo "Compilat cu succes."

run: $(TARGET)
	@./$(TARGET)

clean:
	@rm -f $(TARGET)
	@echo "Eliminat cu succes."
