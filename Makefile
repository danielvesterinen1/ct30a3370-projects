CC = cc
CFLAGS = -std=c11 -Wall -Wextra -Werror -pedantic

.PHONY: all test clean
all: reverse
reverse: reverse.c
	$(CC) $(CFLAGS) reverse.c -o reverse
test: reverse
	python3 test_reverse.py
clean:
	rm -f reverse
