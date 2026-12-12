#ifndef GET_LETTER_H
#define GET_LETTER_H

#include <common/array.h>
#include <image/image.h>

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stddef.h>

// Components lower than this are not letters
#define MIN_LETTER_HEIGHT 10

// Letters: the connected components of black pixels of an image.
// Next steps: letter_groups.h (groups), letter_grid.h (grid and words),
// workflow.h (the whole chain).

// A Rect uses image coordinates (x is the column, y the row). A pixel
// (row, col) is stored at binary_pixels[width * row + col].
typedef struct { size_t x, y, w, h; } Rect;

typedef struct {
    size_t size;        // Number of black pixels
    Rect *rectangle;    // The rectangle of the letter
    unsigned char gray; // Mean gray of the black pixels (0: unknown)
} Letter;


/*
 *
 *      Function component_bounding_box
 *
 *      Description: find the connected component of black pixels starting
 *                   at (row, col) (8-connectivity), erase it from pixels
 *                   and compute its bounding rectangle
 *
 *      Arguments:
 *          BinaryPixel * pixels: the binary pixels (modified: the
 *                                component is set to white)
 *          size_t row: the row of the starting pixel
 *          size_t col: the column of the starting pixel
 *          size_t height: the number of rows of the image
 *          size_t width: the number of columns of the image
 *          Rect ** rect: output, the bounding rectangle (allocated, NULL
 *                        if the result is 0)
 *
 *      Return:
 *          0: no black pixel at (row, col) or error
 *          size_t: the number of black pixels in the component
 *
 */
size_t component_bounding_box(BinaryPixel *pixels,
    size_t row,
    size_t col,
    size_t height,
    size_t width,
    Rect **rect);


/*
 *
 *      Function find_letters
 *
 *      Description: extract all the letters (connected components of
 *                   black pixels) of an image. The image is not modified.
 *                   The letters are in line-by-line scan order.
 *
 *      Arguments:
 *          Image * image: the binarized image
 *          size_t * size: output, the number of letters found
 *
 *      Return:
 *          NULL: error
 *          Letter *: the list of letters (to free with free_letters)
 *
 */
Letter *find_letters(Image *image, size_t *size);


/*
 *
 *      Function sort_by_height
 *
 *      Description: sort the letters by the height (rectangle->h) of their
 *                   rectangle, in ascending order
 *
 *      Arguments:
 *          Letter * letters: the list of letters (modified)
 *          size_t size: the number of letters
 *
 */
void sort_by_height(Letter *letters, size_t size);


/*
 *
 *      Function filter_by_height
 *
 *      Description: delete the debris (height under MIN_LETTER_HEIGHT,
 *                   more than 4 times as wide as high, more than 8 times
 *                   as high as wide, or less than 10% of black pixels),
 *                   then the letters lighter than halfway between the
 *                   median gray and white. Sort the other letters by
 *                   rectangle height and delete all those whose height is
 *                   not in [2/3 median, 3/2 median]. The median is the
 *                   letter at index size / 2 after the sort
 *
 *      Arguments:
 *          Letter ** letters: the list of letters (modified, may be
 *                             reallocated; freed and set to NULL if no
 *                             letter is left)
 *          size_t * size: the number of letters (updated)
 *
 */
void filter_by_height(Letter **letters, size_t *size);


/*
 *
 *      Function split_touching_letters
 *
 *      Description: cut the components made of several letters that touch
 *                   each other: wider than 1.1 times their height, with a
 *                   column holding at most a fifth of the height in black
 *                   pixels. The cut is made in the emptiest such column,
 *                   and the pieces are cut again if needed. The letters
 *                   are then sorted by height
 *
 *      Arguments:
 *          Image * image: the binarized image of the letters
 *          Letter ** letters: the list of letters (modified, may be
 *                             reallocated)
 *          size_t * size: the number of letters (updated)
 *
 *      Return:
 *          0: success (also when there is nothing to do)
 *          -1: allocation error, the list is still valid
 *
 */
int split_touching_letters(const Image *image, Letter **letters, size_t *size);


/*
 *
 *      Function free_letters
 *
 *      Description: free a list of letters and their rectangles
 *
 *      Arguments:
 *          Letter * letter: the list of letters
 *          size_t size: the number of letters
 *
 */
void free_letters(Letter *letter, size_t size);

#endif // GET_LETTER_H
