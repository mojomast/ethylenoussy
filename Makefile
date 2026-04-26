CC = gcc
CFLAGS = -Wall -Wextra -std=c11 -O2
TARGET = ethyleno
SRC = main.c ethyleno.c
TEST_SRC = test_ethyleno.c ethyleno.c

.PHONY: all test clean

all: $(TARGET)

$(TARGET): $(SRC) ethyleno.h
	$(CC) $(CFLAGS) -o $(TARGET) $(SRC)

test: $(TEST_SRC) ethyleno.h greatest.h
	$(CC) $(CFLAGS) -o test_runner $(TEST_SRC)
	./test_runner

clean:
	rm -f $(TARGET) test_runner *.o
