# Makefile
NAME     	:= ocr
CC       	:= gcc

SRC_DIR  	:= src
INC_DIR  	:= include
TEST_DIR 	:= tests
BUILD    	:= build
BIN 		:= bin

CPPFLAGS 	:= -I$(INC_DIR)
CFLAGS   	:= -Wall -Wextra -Werror -std=gnu17 -g -MMD -MP
LDLIBS   	:= -lSDL2 -lm          # ou : $(shell pkg-config --libs sdl2) -lm

# bibliothèque commune : tout sauf main.c
LIB_SRCS := search_word array matrix random
LIB_OBJS := $(addprefix $(BUILD)/,$(addsuffix .o,$(LIB_SRCS)))
OBJS     := $(LIB_OBJS) $(BUILD)/main.o
DEPS     := $(OBJS:.o=.d)

RENDU_ocr       := $(OBJS)
RENDU_solver    := $(BUILD)/solver.o $(BUILD)/search_word.o
RENDU_interface := $(BUILD)/interface.o

RENDU_BINS := $(addprefix $(BIN)/,ocr solver interface)

# dépendances pour test (TEST_DEPS_<nom du fichier> := <dep 1> hors du ficheir principale)
TEST_DEPS_array 		:= 
TEST_DEPS_matrix 		:= 
TEST_DEPS_random 		:= 
TEST_DEPS_search_word 	:= 

TESTS := $(patsubst $(TEST_DIR)/%.c,$(BUILD)/%,$(wildcard $(TEST_DIR)/test_*.c))

all: $(RENDU_BINS)

$(BIN)/ocr: $(RENDU_ocr) | $(BIN)
	$(CC) $(CFLAGS) $^ -o $@ $(LDLIBS)

$(BIN)/solver: $(RENDU_solver) | $(BIN)
	$(CC) $(CFLAGS) $^ -o $@ $(LDLIBS)

$(BIN)/interface: $(RENDU_interface) | $(BIN)
	$(CC) $(CFLAGS) $^ -o $@ $(LDLIBS)

$(BIN):
	mkdir -p $@

$(NAME): $(OBJS)
	$(CC) $(CFLAGS) $^ -o $@ $(LDLIBS)

$(BUILD)/%.o: $(SRC_DIR)/%.c | $(BUILD)
	$(CC) $(CPPFLAGS) $(CFLAGS) -c $< -o $@

# chaque test lie test_<x>.c avec build/<x>.o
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