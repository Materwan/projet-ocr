# Makefile

NAME_ALL = main
DEPS_ALL = src/main.c

CC = gcc
CFLAGS = -Wall -Wextra -Werror -g -fsanitize=address
SDLFLAGS = -lSDL2

all: $(DEPS_ALL)
	$(CC) $(CFLAGS) $^ -o $(NAME_ALL)

interface: src/interface.c
	$(CC) $(CFLAGS) $(SDLFLAGS) $^ -o interface

solver: src/solver.c
	$(CC) $(CFLAGS) $^ -o solver

%: src/%.c
	$(CC) $(CFLAGS) $^ -o $@

test_%: tests/test_%.c src/%.c
	$(CC) $(CFLAGS) $^ -o $@.bin
	./$@.bin

test_utils_random: tests/test_utils_random.c src/utils_random.c
	$(CC) $(CFLAGS) $^ -o $@.bin -lm
	./$@.bin

test_utils_matrix: tests/test_utils_matrix.c src/utils_matrix.c src/utils_random.c
	$(CC) $(CFLAGS) $^ -o $@.bin -lm
	./$@.bin

test_ai: tests/test_ai.c src/ai.c src/loss.c src/utils_matrix.c src/utils_array.c src/utils_random.c
	$(CC) $(CFLAGS) $^ -o $@.bin -lm
	./$@.bin

clean: 
	$(RM) $(NAME_ALL) solver interface
	$(RM) test_*.bin

.PHONY: all clean
