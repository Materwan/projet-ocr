CC       := gcc
CPPFLAGS := -Iinclude
CFLAGS   := -Wall -Wextra -Werror -g -fsanitize=address -MMD -MP
LDLIBS   := -lSDL2 -lm

SRC_DIR  := src
TEST_DIR := tests
BUILD    := build
BIN      := bin

# common library, except main.c
LIB   := $(addprefix $(BUILD)/,array.o matrix.o random.o search_word.o)
TESTS := $(addprefix $(BIN)/test_,array matrix random search_word)

all: $(BIN)/ocr $(BIN)/solver $(BIN)/interface

$(BIN)/ocr: $(BUILD)/main.o $(LIB) | $(BIN)
	$(CC) $(CFLAGS) $^ -o $@ $(LDLIBS)

# solver only needs search_word, interface only needs its own object
$(BIN)/solver: $(BUILD)/solver.o $(BUILD)/search_word.o | $(BIN)
	$(CC) $(CFLAGS) $^ -o $@ $(LDLIBS)

$(BIN)/%: $(BUILD)/%.o | $(BIN)
	$(CC) $(CFLAGS) $^ -o $@ $(LDLIBS)

# each test = test_<x>.c linked with <x>.o
$(BIN)/test_%: $(TEST_DIR)/test_%.c $(BUILD)/%.o | $(BIN)
	$(CC) $(CPPFLAGS) $(CFLAGS) $^ -o $@ $(LDLIBS)

$(BUILD)/%.o: $(SRC_DIR)/%.c | $(BUILD)
	$(CC) $(CPPFLAGS) $(CFLAGS) -c $< -o $@

test: $(TESTS)
	for t in $(TESTS); do ./$$t || exit 1; done

$(BUILD) $(BIN):
	mkdir -p $@

clean:
	rm -rf $(BUILD) $(BIN)

-include $(wildcard $(BUILD)/*.d)

.DELETE_ON_ERROR:
.PHONY: all test clean
