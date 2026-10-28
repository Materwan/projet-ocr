#ifndef GET_GRILLE_H
#define GET_GRILLE_H
#include <SDL2/SDL.h>
#include <SDL2/SDL_image.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stddef.h>
#include "utils_array.h"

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

#endif // GET_GRILLE_H