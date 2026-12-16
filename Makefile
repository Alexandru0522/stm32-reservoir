CC      := gcc
CFLAGS  := -Wall -Wextra -std=c11 -O2 -Isrc
LDFLAGS := -lm

SIM_DIR := pc_sim
SRC_DIR := src

ifeq ($(OS),Windows_NT)
	TARGET := $(SIM_DIR)\sim_rezervor.exe
	RUN_CMD := $(TARGET)
	RM_CMD  := cmd /c if exist "$(TARGET)" del /Q "$(TARGET)"
else
	TARGET := $(SIM_DIR)/sim_rezervor
	RUN_CMD := ./$(TARGET)
	RM_CMD  := rm -f $(TARGET)
endif

SRCS := $(SIM_DIR)/test_pc.c $(SRC_DIR)/tank_math.c
HDRS := $(SRC_DIR)/tank_math.h $(SRC_DIR)/tank_config.h

.PHONY: all run clean

all: $(TARGET)

$(TARGET): $(SRCS) $(HDRS)
	@$(CC) $(CFLAGS) $(SRCS) -o "$(TARGET)" $(LDFLAGS)
	@echo Compilat cu succes.

run: $(TARGET)
	@$(RUN_CMD)

clean:
	@$(RM_CMD)
	@echo Eliminat cu succes.