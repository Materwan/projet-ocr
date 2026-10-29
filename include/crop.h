#ifndef CROP_H
#define CROP_H

#include "get_grid.h"

#define LETTER_SIZE 28

/*
 *
 *      Function extract_letter
 *
 *      Description: Extract a lettre from the position of the cell.
 * 
 *      Arguments:
 *          image: the image from which extract the letter
 *          cell: the cellule position to extract
 *          
 *      Return:
 *          NULL: error
 *          image: the extracted image
 * 
 */
Image *extract_letter(const Image *image, Rect cell);

/*
 *
 *      Function extract_all
 *
 *      Description: Extract all the images from the grid.
 * 
 *      Arguments:
 *          image: the image from which extract
 *          grid: the grid that contain the images positions
 *          
 *      Return:
 *          0: on success
 *          1: on fail
 * 
 */
int extract_all(const Image *image, Grid *grid);

/*
 *
 *      Function letter_normalize
 *
 *      Description: Normalize the size of an image.
 * 
 *      Arguments:
 *          image: the image to resize
 *          
 *      Return:
 *          NULL: error
 *          Image: the normalize image
 * 
 */
Image *letter_normalize(const Image *image);

#endif