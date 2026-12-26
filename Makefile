CC = gcc
CFLAGS = -Wall -Wextra -std=c11
SRCS = file.c editor.c terminal.c vim.c History.c main.c
TARGET = minivim.exe

.PHONY: all clean

all: $(TARGET)

$(TARGET): $(SRCS)
	$(CC) $(CFLAGS) $(SRCS) -o $(TARGET)

clean:
	if exist $(TARGET) del /Q $(TARGET)