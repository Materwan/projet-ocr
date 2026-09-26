# Makefile

NAME_ALL = main
DEPS_ALL = src/main.c src/interface.c

CC = gcc
CFLAGS = -Wall -Wextra -Werror -g -fsanitize=address
SDLFLAGS = -lSDL2

all: $(DEPS_ALL)
	$(CC) $(CFLAGS) $(SDLFLAGS) $^ -o $(NAME_ALL)

solver: src/solver.c
	$(CC) $(CFLAGS) $^ -o solver

%: src/%.c
	$(CC) $(CFLAGS) $^ -o $@

test_%: tests/test_%.c src/%.c
	$(CC) $(CFLAGS) $^ -o $@.bin
	./$@.bin

clean: 
	$(RM) $(NAME_ALL) solver
	$(RM) test_*.bin

.PHONY: all clean
