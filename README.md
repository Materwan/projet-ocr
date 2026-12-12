# OCR Word Search Solver

> **Note:** this repository is only a modified copy of another repository.

Goal: give the program a picture (a photo or a scan) of a word search grid. It
reads the letters, finds the grid and the word list, and displays the solved
grid.

EPITA S3 project, 2026/2027.

## Quick start

After installing the dependencies below:

```bash
make
./ocr
```

Click EXAMPLE, then OPEN, then SOLVE: the words are circled on the grid.

## Current state

- **Working**: the word search solver (all 8 directions), the graphical
  interface, and the whole chain from a grid image to the word coordinates.
- **Limits**: grid detection is not reliable yet. The image steps are tuned on
  the sample grids in `images/`.

## Installation

You need gcc, make, SDL2 and SDL2_image (`pkg-config` is optional, it only
finds the SDL flags). The BROWSE button of the interface also
needs `zenity`:

```bash
sudo apt install build-essential pkg-config libsdl2-dev libsdl2-image-dev zenity
```

Then, from the project root:

```bash
make            # build every program in the project root
make solver     # build one program: ai processing solver ocr pipeline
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

`processing` takes an image of a grid, writes a copy with a red square
around each detected letter, and saves every cut letter as an image in
`letters/<input name>/`:

```bash
./processing images/level_1_image_1.png output.png
# 17 x 17 letters detected, saved at output.png
```

Exit code `0` on success, `1` on any error (bad usage, image not loaded, no
grid found, image not saved).

Two sample grids per level (1 to 3) are in `images/`.

### Pipeline

`pipeline` reads a grid image, prints its letters, then the coordinates of
each word found in it. It needs the model file `model` at the project root.

```bash
./pipeline images/level_1_image_1.png
```

### Graphical interface

`./ocr` opens an 800x600 window. It needs the model file `model` at the project
root.

| Button        | Action                                             |
|---------------|----------------------------------------------------|
| `EXAMPLE`     | load a sample grid                                 |
| `BROWSE`      | choose an image file                               |
| `OPEN`        | go to the solving screen with the loaded image     |
| `ROTATE`      | rotate by the angle typed on the keyboard (degrees) |
| `DESKEW`      | straighten the image automatically                 |
| `CONTRAST`    | stretch the contrast                               |
| `CLEAN`       | black and white image without the small noise      |
| `RESET`       | reload the image, without the corrections          |
| `SOLVE`       | circle the words on the image, print their         |
|               | coordinates to the console                         |
| `SAVE`        | save the result in `results/`                      |
| `INFO`        | show the help screen                               |
| `BACK`        | go back to the previous screen                     |
| `QUIT`        | close the window (so does the Escape key)          |

An image can also be dropped on the window. `SAVE` writes two files:
`<image>_solved.png` (the annotated image) and `<image>_words.txt` (the
coordinates of each word).

### Training the neural network

The letters are read by a dense network (784 inputs, two hidden layers of 512
and 256, 26 outputs). The trained network is the `model` file, so there is no
need to train it to use the program.

```bash
./ai
```

**This overwrites `model`.** `ai` trains a new network for 15 epochs on the
images in `dataset/`, which is not in the repository. It expects one folder per
letter, `dataset/a` to `dataset/z`, holding images of that letter. 80 % of the
images are used for training and 20 % for validation (about 95 % accuracy on
the latter when the parameters were chosen).

## Repository layout

```
apps/      executables, one file each: main (ocr), solver, processing, pipeline, ai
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
