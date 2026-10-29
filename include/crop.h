#ifndef CROP_H
#define CROP_H

#include <math.h>

#include "get_grid.h"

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
 *      Description: Normalize the size of an image.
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

#endif