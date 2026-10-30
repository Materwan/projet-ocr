CC       := gcc
CFLAGS   := -Wall -Wextra -Werror -g -fsanitize=address
LDLIBS   := -lSDL2 -lSDL2_image -lm

SRC_DIR  := src
TEST_DIR := tests
BUILD    := build
BIN      := bin

# common library, except main.c
LIB   := $(addprefix $(BUILD)/,array.o matrix.o random.o search_word.o)
TESTS := $(patsubst $(TEST_DIR)/test_%.c,$(BIN)/test_%,$(wildcard $(TEST_DIR)/test_*.c))

all: main solver processing ai

main: $(BUILD)/main.o $(LIB) | $(BIN)
	$(CC) $(CFLAGS) $^ -o $(BIN)/$@ $(LDLIBS)

solver: $(BUILD)/solver.o $(BUILD)/search_word.o | $(BIN)
	$(CC) $(CFLAGS) $^ -o $(BIN)/$@

processing: $(BUILD)/processing.o $(BUILD)/array.o $(BUILD)/image.o $(BUILD)/get_grid.o $(BUILD)/crop.o | $(BIN)
	$(CC) $(CFLAGS) $^ -o $(BIN)/$@ $(LDLIBS)

ai: $(BUILD)/ai.o $(BUILD)/ml.o $(BUILD)/matrix.o $(BUILD)/random.o $(BUILD)/loss.o | $(BIN)
	$(CC) $(CFLAGS) $^ -o $(BIN)/$@ $(LDLIBS)

$(BIN)/test_%: $(TEST_DIR)/test_%.c $(BUILD)/%.o | $(BIN)
	$(CC) $(CFLAGS) $^ -o $@ $(LDLIBS)

$(BIN)/test_convolution: $(BUILD)/array.o $(BUILD)/image.o

$(BIN)/test_image: $(BUILD)/array.o

$(BIN)/test_crop: $(BUILD)/array.o $(BUILD)/image.o $(BUILD)/get_grid.o

$(BIN)/test_get_grid: $(BUILD)/array.o $(BUILD)/image.o

$(BIN)/test_ml: $(BUILD)/loss.o $(BUILD)/matrix.o $(BUILD)/array.o $(BUILD)/random.o

$(BIN)/test_matrix: $(BUILD)/random.o

test_%: $(BIN)/test_% ;

$(BUILD)/%.o: $(SRC_DIR)/%.c | $(BUILD)
	$(CC) $(CFLAGS) $^ -c -o $@

tests: $(TESTS)
	for t in $(TESTS); do ./$$t || exit 1; done

$(BUILD) $(BIN):
	mkdir -p $@

clean:
	rm -rf $(BUILD) $(BIN)

.PHONY: all tests clean
