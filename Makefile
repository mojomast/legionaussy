CC = gcc
CFLAGS = -Wall -Wextra -std=c11 -O2
TARGET = legiona
LIB = liblegiona.a
SRC = legiona.c
OBJ = legiona.o
TEST_SRC = test_legiona.c

.PHONY: all test clean

all: $(LIB) $(TARGET)

$(OBJ): legiona.c legiona.h
	$(CC) $(CFLAGS) -c legiona.c -o $(OBJ)

$(LIB): $(OBJ)
	ar rcs $(LIB) $(OBJ)

$(TARGET): main.c $(LIB) legiona.h
	$(CC) $(CFLAGS) -o $(TARGET) main.c $(LIB)

test_runner: $(TEST_SRC) legiona.c legiona.h greatest.h
	$(CC) $(CFLAGS) -o test_runner $(TEST_SRC) legiona.c

test: test_runner
	./test_runner

clean:
	rm -f $(TARGET) $(LIB) $(OBJ) test_runner
