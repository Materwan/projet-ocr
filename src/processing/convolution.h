#ifndef CONVOLUTION_H
#define CONVOLUTION_H

#include <common/array.h>

#include <SDL2/SDL.h>
#include <SDL2/SDL_image.h>

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stddef.h>
#include <math.h>

/*
 *
 *      Function filter
 *
 *      Description: calculate the sum of array_image(i,j)*array_kernel(i,j)
 * 
 *      Arguments:
 *          struct array* image: a image
 *          struct array* kernel: a matrix
 *          size_t x: a horizontal position of a pixel
 *          size_t y: a vertical position of a pixel
 *          
 *      Return:
 *          double: the sum of array_image(i,j)*array_kernel(i,j) with (x,y) 
 *               the position of the pixel in the left corner of the kernel
 * 
 */

double filter(array* image,array* kernel, size_t x, size_t y);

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

#endif // CONVOLUTION_H