CC     = gcc
CFLAGS = -Wall -Wextra -std=c11 -g
TARGET = mymalloc

all: $(TARGET)

$(TARGET): main.c mymalloc.c mymalloc.h
	$(CC) $(CFLAGS) -o $(TARGET) main.c mymalloc.c

run: $(TARGET)
	./$(TARGET)

test: test.c mymalloc.c mymalloc.h
	$(CC) $(CFLAGS) -o test_runner test.c mymalloc.c
	./test_runner

clean:
	$(RM) $(TARGET) $(TARGET).exe test_runner test_runner.exe

.PHONY: all run test clean
