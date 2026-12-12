# OCR Word Search Solver

Goal: give the program a picture (a photo or a scan) of a word search grid. It
reads the letters, finds the grid and the word list, and displays the solved
grid.

EPITA S3 project, 2026/2027.

## Current state

- **Solver**: finds a word in a text grid, in all 8 directions. Working.
- **Image pipeline**: loads an image, straightens it (automatic deskew),
  converts it to grayscale, binarizes it (Sauvola thresholding), detects the
  cells of the grid and draws a square around each letter. Works on the level
  1 sample images, but grid detection is not reliable yet.
- **Letter recognition**: a small dense neural network (`ai`) reads the
  letters of the grid and of the words. `pipeline` (`src/pipeline`) chains
  the image steps (without the deskew) and returns the grid, the words and
  the annotated image. The interface's RESOUDRE button uses it and prints the
  coordinates of each word to the console.

## Installation

You need gcc, make, SDL2 and SDL2_image (`pkg-config` is optional, it only
finds the SDL flags):

```bash
sudo apt install build-essential pkg-config libsdl2-dev libsdl2-image-dev
```

Then, from the project root:

```bash
make            # build every program in the project root
make solver     # build one program: ai processing solver ocr interface
make clean      # remove build/ and the programs
```

Objects go to `build/`, which is git-ignored. `solver` does not need SDL, to
build or to run. Every file compiles with `-Wall -Wextra`. Two options, to
combine with a `make clean` when you change them:

```bash
make SANITIZE=1   # AddressSanitizer
make WERROR=1     # warnings are errors (used by the CI)
```

`make style` checks the 80 columns and trailing spaces rules.
`make fix-style` removes the trailing spaces.
Running `make` once enables the git hooks.

## Tests

There is one test program per file in `tests/`. They run from the project
root, because some load `images/*.png`.

```bash
make tests               # build and run every test
make test_crop           # build one test only (build/tests/test_crop)
make run_test_crop       # build and run one test
```

To add a test, create `tests/test_<name>.c`: `make tests` picks it up. If it
needs a module, add one line in the "Tests" block of the `Makefile`, for
example `$(T)test_convolution: $(PROCESSING) $(IMAGE) $(COMMON)`.

## Usage

### Solver

`solver` looks for a word in a grid stored in a text file. The grid has one
row per line, made of letters. Empty lines are skipped, and CRLF line endings
are accepted. All rows must have the same length.

```
HORIZONTAL
DXRAHCLBGA
DIKCILEOKC
...
```

```bash
./solver grid.txt HORIZONTAL
(0,0)(9,0)
```

The output gives the position `(x,y)` of the first letter of the word, then
the position of the last letter, counted from the top-left corner `(0,0)`.
If the word is not in the grid, the program prints `Not found`. The word and
the grid are case-insensitive.

Exit codes: `0` found, `1` not found, `2` missing argument, `3` empty file,
`4` file not found, `5` invalid grid or word, `9` memory allocation failed.

### Image pipeline

`processing` takes an image of a grid and writes a copy with a red square
around each detected letter:

```bash
./processing images/level_1_image_1.png output.png
# 17 x 17 letters detected, saved at output.png
```

Exit code `0` on success, `1` on any error (bad usage, image not loaded, no
grid found, image not saved).

One sample grid per level (1 to 3) is in `images/`.

### Pipeline

`pipeline` reads a grid image, prints its letters, then the coordinates of
each word found in it. It needs the model file `model` at the project root.

```bash
./pipeline images/level_1_image_1.png
```

### Graphical interface and neural network

- `ocr` (`apps/main.c`) currently returns without doing anything.
- `interface` (`apps/interface.c`) opens an 800x600 window, drawn by
  `interface()` in `src/interface/interface.c`, that closes with the window's
  close button or the Escape key.
- `ai` (`apps/ai.c`) runs a small training demo on a dense network
  (`src/ai/ai.c`).

## Repository layout

```
apps/      executables, one file each: main (ocr), solver, processing, pipeline, ai, interface
images/    sample grids, one per level
src/       one folder per module
  common/      array, matrix and random numbers (no SDL)
  image/       image loading and saving, grayscale and binary conversion (SDL)
  processing/  grid detection, cropping and the processing pipeline
  ai/          dense neural network
  solver/      word search in a text grid
  pipeline/    image to grid and words (uses processing, ai)
  interface/   SDL window
tests/     unit tests, one file per module (test_<module>.c)
```

## Authors

Amaury Giraud-Laforet, Florian Croiset, Titouan Marty and Erwan Mercier.
See `AUTHORS`.
