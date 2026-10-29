#ifndef IMAGE_H
#define IMAGE_H

#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <stdbool.h>

#include "../include/array.h"

typedef struct { unsigned char r, g, b, a; } ColoredPixel;

typedef struct { unsigned char gray; } GrayPixel;

typedef struct { bool black; } BinaryPixel; // black is a boolean

typedef enum {
    COLOR,
    GRAY,
    BINARY
} image_type;

typedef struct {
    const char *filename;           // NULL if no file
    size_t width;
    size_t height;

    // NULL by default
    ColoredPixel *color_pixels;
    GrayPixel *gray_pixels;
    BinaryPixel *binary_pixels;
    
} Image;

/*
 *
 *      Function create_image
 *
 *      Description: Create a blank image
 * 
 *      Arguments:
 *          w: the width
 *          h: the height
 * 
 *      Return:
 *          Image*: if success
 *          NULL: if fail
 * 
 */
Image *create_image(size_t w, size_t h);

/*
 *
 *      Function load_image
 *
 *      Description: Load an image from a file
 * 
 *      Arguments:
 *          filename: path to the image file
 * 
 *      Return:
 *          Image*: if success
 *          NULL: if fail
 * 
 */
Image *load_image(const char *filename);

/*
 *
 *      Function image_to_gray
 *
 *      Description: Convert an image to grayscale
 * 
 *      Arguments:
 *          image: pointer to the image to convert
 * 
 *      Return:
 *          0: if success
 *          -1: if fail
 *
 */
int image_to_gray(Image *image);

/*
 *
 *      Function save_image
 *
 *      Description: Save an image to a file
 * 
 *      Arguments:
 *          image: pointer to the image to save
 *          filename: path to the output file
 *          image_type: COLOR or GRAY, the representation to save
 * 
 *      Return:
 *          0: if success
 *          -1: if fail
 * 
 */
int save_image(Image *image, const char *filename, image_type image_type);

/*
 *
 *      Function free_image
 *
 *      Description: Free the memory allocated for an image
 * 
 *      Arguments:
 *          image: pointer to the image to free
 * 
 *      Return:
 *          void
 * 
 */
void free_image(Image *image);

/*
 *
 *      Function gray_image_to_array
 *
 *      Description: Convert the grayscale pixels of an image to an array
 *
 *      Arguments:
 *          image: pointer to the image to convert
 *
 *      Return:
 *          array*: if success
 *          NULL: if fail
 *
 */
array *gray_image_to_array(Image *image);

#endif