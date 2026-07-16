CC = gcc
CFLAGS = -std=c11 -Wall -Wextra -Wpedantic -O2
TARGET = hw3

.PHONY: all clean

all: $(TARGET)

$(TARGET): hw3.c
	$(CC) $(CFLAGS) -o $(TARGET) hw3.c

clean:
	rm -f $(TARGET)
