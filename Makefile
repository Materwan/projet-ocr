# Makefile

NAME_ALL = main
NAME_SOLVER = solver

CC = gcc
CFLAGS = -Wall -Wextra -Werror -g -fsanitize=address -Iinclude
SDLFLAGS = -lSDL2

SRC_ALL = src/main.c src/interface.c

all: $(SRC_ALL)
	$(CC) $(CFLAGS) $^ -o $(NAME_ALL) $(SDLFLAGS)

solver: src/solver.c
	$(CC) $(CFLAGS) $^ -o $(NAME_SOLVER)

clean: 
	$(RM) main solver

.PHONY: all solver clean
