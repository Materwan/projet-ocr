#ifndef PREPROCESSING_H
#define PREPROCESSING_H
#include <SDL2/SDL.h>
#include <SDL2/SDL_image.h>
#include "utils_array.h"

typedef struct { 
    unsigned int r, g, b, a; 
} Pixel;

typedef struct {
    unsigned int gray;
} GrayPixel;

typedef struct {
    const char *filename;
    size_t width;
    size_t height;
    Pixel *color_pixels;
    GrayPixel *gray_pixels;
} Image;

enum image_type {
    COLOR,
    GRAY,
};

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
int save_image(Image *image, const char *filename, enum image_type image_type);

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

#endif // PREPROCESSING_H