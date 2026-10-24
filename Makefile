# Makefile

NAME_ALL = main
NAME_SOLVER = solver

CC = gcc
CFLAGS = -Wall -Wextra -Werror -g -fsanitize=address

all: src/main.c
	$(CC) $(CFLAGS) $^ -o $(NAME_ALL)

solver: src/solver.c src/search_word.c 
	$(CC) $(CFLAGS) $^ -o $(NAME_SOLVER)

clean: 
	$(RM) main solver

.PHONY: all solver clean