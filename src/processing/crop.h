#ifndef CROP_H
#define CROP_H

#include <processing/letter_grid.h>

#include <math.h>

#define LETTER_SIZE 28

/*
 *
 *      Function extract_letter
 *
 *      Description: Extract a letter from the position of the cell.
 *
 *      Arguments:
 *          image: the image from which extract the letter
 *          cell: the cell position to extract (must be non empty and
 *                entirely inside the image)
 *
 *      Return:
 *          NULL: error
 *          image: the extracted image (binary pixels only), to free with
 *                 free_image
 *
 */
Image *extract_letter(const Image *image, Rect cell);

/*
 *
 *      Function letter_normalize_size
 *
 *      Description: Normalize the size of an image. The aspect ratio is kept
 *                   (the longest side fills LETTER_SIZE), the image is centred
 *                   and the empty border is filled with white pixels.
 *
 *      Arguments:
 *          image: the image to resize
 *
 *      Return:
 *          NULL: error
 *          Image: the normalized image (LETTER_SIZE x LETTER_SIZE, binary
 *                 pixels only), to free with free_image
 *
 */
Image *letter_normalize_size(const Image *image);

/*
 *
 *      Function extract_all
 *
 *      Description: Extract all the images from the grid.
 *                   Fill grid->images[row][col] from grid->rectangles[row][col]
 *                   (grid->height rows, grid->width columns).
 *
 *      Arguments:
 *          image: the image from which extract
 *          grid: the grid that contain the images positions
 *
 *      Return:
 *          0: on success
 *          1: on fail (grid->images is NULL and nothing is leaked)
 *
 */
int extract_all(const Image *image, Grid *grid);

/*
 *
 *      Function shrink_rectangles
 *
 *      Description: Shrink every rectangle of the grid by margin pixels on
 *                   each side, to keep the lines of the grid out of the
 *                   letters. To call before extract_all.
 *
 *      Arguments:
 *          grid: the grid that contain the rectangles
 *          margin: the number of pixels removed on each side
 *
 *      Return:
 *          0: on success
 *          1: on fail (a rectangle would become empty, the grid is unchanged)
 *
 */
int shrink_rectangles(Grid *grid, size_t margin);

#endif