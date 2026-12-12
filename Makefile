# Enable the versioned git hooks
$(shell git config core.hooksPath .githooks 2>/dev/null)

# make                 build every program in the project root
# make solver          build one program (ai processing solver ocr interface)
# make tests           build and run every unit test
# make test_crop       build one test only (build/tests/test_crop)
# make run_test_crop   build and run one test
# make style           check the 80 columns / trailing spaces rules
# make clean           remove build/ and the programs
#
# Options: make SANITIZE=1 (AddressSanitizer), make WERROR=1 (-Werror).
# Run "make clean" first when you change them.

CC     := gcc
BUILD  := build
APPS   := ai processing solver ocr interface pipeline

SDL_CFLAGS := $(shell pkg-config --cflags sdl2 SDL2_image 2>/dev/null)
SDL_LIBS   := $(shell pkg-config --libs sdl2 SDL2_image 2>/dev/null \
                || echo -lSDL2 -lSDL2_image)

CFLAGS := -std=gnu11 -Wall -Wextra -O2 -g -fopenmp -Isrc $(SDL_CFLAGS) -MMD -MP
LDLIBS := -lm
LDFLAGS += -fopenmp

ifdef SANITIZE
CFLAGS  += -fsanitize=address -fno-omit-frame-pointer
LDFLAGS += -fsanitize=address
endif
ifdef WERROR
CFLAGS  += -Werror
endif

# Objects of a module (src/<module>/*.c).
obj = $(patsubst %.c,$(BUILD)/%.o,$(wildcard src/$(1)/*.c))
COMMON     := $(call obj,common)
# the dataset frames its letters with processing/crop.c, like the recognition
AI         := $(call obj,ai) $(BUILD)/src/processing/crop.o
IMAGE      := $(call obj,image)
INTERFACE  := $(call obj,interface)
PROCESSING := $(call obj,processing)
SOLVER     := $(call obj,solver)
PIPELINE   := $(call obj,pipeline)

TESTS := $(patsubst tests/%.c,%,$(wildcard tests/test_*.c))
T     := $(BUILD)/tests/
TEST_BINS := $(addprefix $(T),$(TESTS))

link = $(CC) $(LDFLAGS) $^ -o $@ $(LDLIBS)

all: $(APPS)

# Programs: apps/<name>.c plus the modules they need.
solver processing ai interface pipeline: %: $(BUILD)/apps/%.o
	$(link)
ocr: $(BUILD)/apps/main.o
	$(link)

solver:     $(SOLVER) $(COMMON)
ai:         $(AI) $(COMMON) $(IMAGE)
processing: $(PROCESSING) $(IMAGE) $(COMMON) $(AI)
interface:  $(INTERFACE) $(PIPELINE) $(PROCESSING) $(AI) $(SOLVER) $(IMAGE) $(COMMON)
pipeline:   $(PIPELINE) $(PROCESSING) $(AI) $(SOLVER) $(IMAGE) $(COMMON)
ocr:        $(PIPELINE) $(PROCESSING) $(AI) $(SOLVER) $(INTERFACE) $(IMAGE) $(COMMON)

# Tests: tests/<name>.c plus the modules they need.
$(TEST_BINS): $(T)%: $(T)%.o
	$(link)

$(T)test_get_letter $(T)test_letter_groups $(T)test_letter_grid \
$(T)test_workflow $(T)test_crop $(T)test_convolution \
$(T)test_processing: $(PROCESSING) $(AI) $(IMAGE) $(COMMON)
$(T)test_array $(T)test_matrix $(T)test_random $(T)test_loading: $(COMMON)
$(T)test_image $(T)test_binary $(T)test_rotate: $(IMAGE) $(COMMON)
$(T)test_ai $(T)test_activation $(T)test_layer $(T)test_loss $(T)test_model \
$(T)test_optimizer $(T)test_train $(T)test_dataset: $(AI) $(COMMON) $(IMAGE)
$(T)test_search_word $(T)test_solver: $(SOLVER) $(COMMON)
$(T)test_utils_interface $(T)test_interface: $(INTERFACE) $(PIPELINE) $(PROCESSING) $(AI) $(SOLVER) $(IMAGE) $(COMMON)
$(T)test_pipeline: $(PIPELINE) $(PROCESSING) $(AI) $(SOLVER) $(IMAGE) $(COMMON)

# Only what uses SDL links it (solver does not). Every test does: the ai
# tests pull image.o through dataset.o.
processing ocr interface ai pipeline: LDLIBS += $(SDL_LIBS)
$(T)test_image $(T)test_crop $(T)test_get_letter $(T)test_letter_groups \
$(T)test_letter_grid $(T)test_workflow \
$(T)test_convolution $(T)test_processing $(T)test_utils_interface $(T)test_interface: LDLIBS += $(SDL_LIBS)

$(TEST_BINS): LDLIBS += $(SDL_LIBS)

# Tests run from the project root: they load images/*.png.
tests: $(TEST_BINS)
	@for t in $(TEST_BINS); do echo "== $$t"; ./$$t || exit 1; done; \
	echo "All tests passed"

$(TESTS): %: $(T)%
$(addprefix run_,$(TESTS)): run_%: %
	./$(T)$*

$(BUILD)/%.o: %.c
	@mkdir -p $(@D)
	$(CC) $(CFLAGS) -c $< -o $@

style:
	@find src apps tests -name '*.[ch]' | xargs awk ' \
	  { l = $$0; gsub(/\t/, "    ", l) } \
	  length(l) > 80 { print FILENAME ":" FNR ": over 80 columns"; bad = 1 } \
	  /[ \t]$$/ { print FILENAME ":" FNR ": trailing whitespace"; bad = 1 } \
	  END { exit bad }'

fix-style:
	@grep -rl --include='*.[ch]' '[[:blank:]]$$' src apps tests | \
	  xargs -r sed -i 's/[[:blank:]]*$$//'

clean:
	rm -rf $(BUILD) $(APPS)

-include $(patsubst %.c,$(BUILD)/%.d,$(wildcard src/*/*.c apps/*.c tests/*.c))

.PHONY: all tests style fix-style clean $(TESTS) $(addprefix run_,$(TESTS))
