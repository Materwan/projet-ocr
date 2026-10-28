CC       := gcc
CFLAGS   := -Wall -Wextra -Werror -g -fsanitize=address
LDLIBS   := -lSDL2 -lm

SRC_DIR  := src
TEST_DIR := tests
BUILD    := build
BIN      := bin

# common library, except main.c
LIB   := $(addprefix $(BUILD)/,array.o matrix.o random.o search_word.o)
TESTS := $(patsubst $(TEST_DIR)/test_%.c,$(BIN)/test_%,$(wildcard $(TEST_DIR)/test_*.c))

all: main solver

main: $(BUILD)/main.o $(LIB)
	$(CC) $(CFLAGS) $^ -o $(BIN)/$@ $(LDLIBS)

solver: $(BUILD)/solver.o $(BUILD)/search_word.o
	$(CC) $(CFLAGS) $^ -o $(BIN)/$@

test_%: $(TEST_DIR)/test_%.c $(BUILD)/%.o
	$(CC) $(CFLAGS) $^ -o $(BIN)/$@ $(LDLIBS)

test: $(TESTS)
	for t in $(TESTS); do ./$$t || exit 1; done

clean:
	rm -rf $(BUILD) $(BIN)

.PHONY: all test clean
