# Makefile

NAME_ALL = main utils_matrix solver

CC = gcc
CFLAGS = -Wall -Wextra -Werror -g -fsanitize=address

OBJS_BIN = $(NAME_ALL)

all: src/main.c
	$(CC) $(CFLAGS) $^ -o $(NAME_ALL)

%: src/%.c
	$(CC) $(CFLAGS) $^ -o $@

test_utils_matrix: tests/test_utils_matrix.c src/utils_matrix.c
	$(CC) $(CFLAGS) $^ -o $@

test_utils_random: tests/test_utils_random.c src/utils_random.c
	$(CC) $(CFLAGS) $^ -o $@ -lm

clean: 
	$(RM) $(OBJS_BIN)

.PHONY: all clean test_utils_matrix