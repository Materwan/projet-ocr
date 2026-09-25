# Makefile

NAME_ALL = main utils_matrix solver

CC = gcc
CFLAGS = -Wall -Wextra -Werror -g -fsanitize=address

OBJS_BIN = $(NAME_ALL)

all: src/main.c
	$(CC) $(CFLAGS) $^ -o $(NAME_ALL)

solver: src/solver.c
	$(CC) $(CFLAGS) $^ -o solver

%: src/%.c
	$(CC) $(CFLAGS) $^ -o $@

clean: 
	$(RM) $(OBJS_BIN)

.PHONY: all clean