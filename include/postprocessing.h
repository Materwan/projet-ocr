#ifndef POSTPROCESSING_H
#define POSTPROCESSING_H
#include <SDL2/SDL.h>
#include <SDL2/SDL_image.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stddef.h>

typedef struct {
    int width;
    int height;
    char mnumber[2];
    int *matrix;
}gray_image;

/*
 *
 *      Function get_from_image
 *
 *      Description: get the value in a image by a x and y
 * 
 *      Arguments:
 *          struct gray_image* image: a image
 *          int x: a verticalhorizontal position of a pixel
 *          int y: a horizontal position of a pixel
 *          
 *      Return:
 *          0: the pixel is located outside the image
 *          int: the value of the pixel in the position (x,y)
 * 
 */

int get_from_image(struct gray_image* image,int x,int y);

/*
 *
 *      Function filter
 *
 *      Description: calculate the sum of matrix_image(i,j)*matrix_kernel(i,j)
 * 
 *      Arguments:
 *          struct gray_image* image: a image
 *          struct matrix* kernel: a 3*3 matrix
 *          int x: a horizontal position of a pixel
 *          int y: a vertical position of a pixel
 *          
 *      Return:
 *          int: the sum of matrix_image(i,j)*matrix_kernel(i,j) with (x,y) 
 *               the position of the pixel in the center of the kernel
 * 
 */

int filter(struct gray_image* image,struct matrix* kernel,int x,int y);

/*
 *
 *      Function convolution
 *
 *      Description: make the matrix of convolution of a image
 * 
 *      Arguments:
 *          struct gray_image* image: a image
 *          struct matrix* kernel: a 3*3 matrix
 *          
 *      Return:
 *          NULL: error
 *          int*: the matrix of convolution 
 * 
 */

int* convolution(struct gray_image* image,struct matrix* kernel);

/*
 *
 *      Function free_all
 *
 *      Description: free all malloc value
 * 
 *      Arguments:
 *          struct gray_image* image: a image
 *          struct matrix* kernel: a 3*3 matrix
 *          int *new_array: a matrix of convolution
 * 
 */

void free_all(struct gray_image* image,struct matrix* kernel,int *new_array);

#endif // POSTPROCESSING_H