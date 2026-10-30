# OCR Word Search Solver

Goal: give the program a picture (a photo or a scan) of a word search grid. It
reads the letters, finds the grid and the word list, and displays the solved
grid.

EPITA S3 project, 2026/2027.

## Current state

- **Solver**: finds a word in a text grid, in all 8 directions. Working.
- **Image pipeline**: loads an image, converts it to grayscale, binarizes it
  (Sauvola thresholding), detects the cells of the grid and draws a square
  around each letter. Works on the level 1 sample images, but grid detection
  is not reliable yet.
- **Letter recognition**: a small dense neural network module exists
  (`ai`), but it is not connected to the pipeline yet.

## Installation

You need gcc, make, SDL2 and SDL2_image:

```bash
sudo apt install build-essential libsdl2-dev libsdl2-image-dev
```

Then, from the project root:

```bash
make            # builds main, solver, processing and ai into bin/
make solver     # builds only the solver (no SDL needed)
make processing # builds only the image pipeline
make ai         # builds only the ai
make tests      # builds and runs every unit test
make clean      # removes build/ and bin/
```

Objects go to `build/`, executables to `bin/`. The Makefile compiles with
`-Wall -Wextra -Werror` and AddressSanitizer.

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
./bin/solver grid.txt HORIZONTAL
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
./bin/processing images/level_1_image_1.png output.png
# 17 x 17 letters detected, saved at output.png
```

Exit code `0` on success, `1` on any error (bad usage, image not loaded, no
grid found, image not saved).

Sample grids (levels 1 to 3) are in `images/`.

### Graphical interface and neural network

- `main` currently returns without doing anything. `interface()` (in
  `src/interface.c`) opens an 800x600 window that closes with the window's
  close button or the Escape key.
- `ai` runs a small training demo on a dense network (`src/ai.c`).

## Repository layout

```
images/    sample grids (levels 1 to 3)
include/   headers (.h), one per module
src/       sources (.c), one per module, plus main.c, solver.c and processing.c
tests/     unit tests, one file per module (test_<module>.c)
```

## Authors

Amaury Giraud-Laforet, Florian Croiset, Titouan Marty and Erwan Mercier.
See `AUTHORS`.
