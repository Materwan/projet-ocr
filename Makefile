# Makefile
NAME     	:= ocr
CC       	:= gcc

SRC_DIR  	:= src
INC_DIR  	:= include
TEST_DIR 	:= tests
BUILD    	:= build
BIN 		:= bin

CPPFLAGS 	:= -I$(INC_DIR)
CFLAGS   	:= -Wall -Wextra -Werror -fsanitize=address -std=gnu17 -g -MMD -MP
LDLIBS   	:= -lSDL2 -lm

# common library, except main.c
LIB_SRCS := search_word array matrix random
LIB_OBJS := $(addprefix $(BUILD)/,$(addsuffix .o,$(LIB_SRCS)))
OBJS     := $(LIB_OBJS) $(BUILD)/main.o
DEPS     := $(OBJS:.o=.d)

RETURN_ocr     		:= $(OBJS)
RETURN_solver   	:= $(BUILD)/solver.o $(BUILD)/search_word.o
RETURN_interface	:= $(BUILD)/interface.o

RETURN_BINS 		:= $(addprefix $(BIN)/,ocr solver interface)

# deps for test files (TEST_DEPS_<file name> := <dep 1> except principal file)
TEST_DEPS_array 		:= 
TEST_DEPS_matrix 		:= 
TEST_DEPS_random 		:= 
TEST_DEPS_search_word 	:= 

TESTS := $(patsubst $(TEST_DIR)/%.c,$(BUILD)/%,$(wildcard $(TEST_DIR)/test_*.c))

all: $(RETURN_BINS)

$(BIN)/ocr: $(RETURN_ocr) | $(BIN)
	$(CC) $(CFLAGS) $^ -o $@ $(LDLIBS)

$(BIN)/solver: $(RETURN_solver) | $(BIN)
	$(CC) $(CFLAGS) $^ -o $@ $(LDLIBS)

$(BIN)/interface: $(RETURN_interface) | $(BIN)
	$(CC) $(CFLAGS) $^ -o $@ $(LDLIBS)

$(BIN):
	mkdir -p $@

$(NAME): $(OBJS)
	$(CC) $(CFLAGS) $^ -o $@ $(LDLIBS)

$(BUILD)/%.o: $(SRC_DIR)/%.c | $(BUILD)
	$(CC) $(CPPFLAGS) $(CFLAGS) -c $< -o $@

# each test link to test_<x>.c with build/<x>.o
$(BIN)/test_%: $(TEST_DIR)/test_%.c $(BUILD)/%.o \
                 $(addprefix $(BUILD)/,$(TEST_DEPS_$*)) | $(BUILD)
	$(CC) $(CPPFLAGS) $(CFLAGS) $^ -o $@ $(LDLIBS)

$(BUILD):
	mkdir -p $@

test: $(TESTS)
	@set -e; for t in $(TESTS); do echo "--- $$t"; ./$$t; done

clean:
	$(RM) -r $(BUILD) $(BIN) $(NAME)

-include $(wildcard $(BUILD)/*.d)

.DELETE_ON_ERROR:
.PHONY: all test clean
