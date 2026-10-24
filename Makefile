# Makefile

NAME_ALL = main
NAME_SOLVER = solver
DEPS_ALL = src/main.c

CC = gcc
CFLAGS = -Wall -Wextra -Werror -g -fsanitize=address
SDLFLAGS = -lSDL2

all: $(DEPS_ALL)
	$(CC) $(CFLAGS) $^ -o $(NAME_ALL)

interface: src/interface.c
	$(CC) $(CFLAGS) $(SDLFLAGS) $^ -o interface

solver: src/solver.c src/search_word.c
	$(CC) $(CFLAGS) $^ -o $(NAME_SOLVER)

%: src/%.c
	$(CC) $(CFLAGS) $^ -o $@

test_%: tests/test_%.c src/%.c
	$(CC) $(CFLAGS) $^ -o $@.bin
	./$@.bin

clean:
	$(RM) $(NAME_ALL) $(NAME_SOLVER) interface
	$(RM) test_*.bin

.PHONY: all solver clean
