#ifndef GET_GRILLE_H
#define GET_GRILLE_H

#include <SDL2/SDL.h>
#include <SDL2/SDL_image.h>

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stddef.h>
#include "utils_array.h"
#include "image.h"


typedef struct { size_t x, y, w, h; } Rect;


typedef struct {
    size_t width;       // Number of columns
    size_t height;      // Number of rows
    Rect **rectangles;  // The list of rectangle of lettrers
    Image **images;     // The list of images of letters
} Grid;

/*
 *
 *      Function get_number_black_pixel_per_line
 *
 *      Description: count sum of black pixel per line
 * 
 *      Arguments:
 *          struct array* image: a image binary black and white in 2 dimension
 *          
 *      Return:
 *          NULL: error
 *          size_t *: sum of black pixel per line
 * 
 */
size_t * get_number_black_pixel_per_line(array * image);

/*
 *
 *      Function get_number_black_pixel_per_column
 *
 *      Description: count sum of black pixel per column
 * 
 *      Arguments:
 *          struct array* image: a image binary black and white in 2 dimension
 *          
 *      Return:
 *          NULL: error
 *          size_t *: sum of black pixel per column
 * 
 */
size_t * get_number_black_pixel_per_column(array * image);

/*
 *
 *      Function occurence_approx
 *
 *      Description: count the occurence with a approximation of the value
 * 
 *      Arguments:
 *          size_t * sum: the list of value
 *          size_t size: the size of the sum
 *          size_t approx: margin of error
 *          
 *      Return:
 *          NULL: error
 *          size_t *: list of occurence
 * 
 */
size_t * occurence_approx(size_t * sum, size_t size, size_t approx);

/*
 *
 *      Function get_grid
 *
 *      Description: extract the grid from an image
 * 
 *      Arguments:
 *          array * image: te image
 *          
 *      Return:
 *          NULL: error
 *          Grid *: the grid
 * 
 */
Grid *get_grid(array *image);

#endif // GET_GRILLE_H