#ifndef POSTPROCESSING_H
#define POSTPROCESSING_H
#include <SDL2/SDL.h>
#include <SDL2/SDL_image.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stddef.h>
#include "utils_matrix.h"
#include "utils_array.h"

/*
 *
 *      Function filter
 *
 *      Description: calculate the sum of matrix_image(i,j)*matrix_kernel(i,j)
 * 
 *      Arguments:
 *          struct array* image: a image
 *          struct array* kernel: a matrix
 *          size_t x: a horizontal position of a pixel
 *          size_t y: a vertical position of a pixel
 *          
 *      Return:
 *          double: the sum of matrix_image(i,j)*matrix_kernel(i,j) with (x,y) 
 *               the position of the pixel in the left corner of the kernel
 * 
 */

double filter(struct array* image, struct array* kernel, size_t x, size_t y);

/*
 *
 *      Function convolution
 *
 *      Description: make the array of convolution of a image
 * 
 *      Arguments:
 *          struct array* image: a image
 *          struct array* kernel: a kernel
 *          
 *      Return:
 *          NULL: error
 *          array*: the array of convolution 
 * 
 */

array* convolution(array* image,array* kernel, size_t strip);

#endif // POSTPROCESSING_H