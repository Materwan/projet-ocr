#ifndef PREPROCESSING_H
#define PREPROCESSING_H

#include <SDL2/SDL.h>
#include <SDL2/SDL_image.h>
#include "array.h"

typedef struct {
    unsigned char r, g, b, a;
} Pixel;

typedef struct {
    unsigned char gray;
} GrayPixel;

typedef struct {
    unsigned char binary; // 1 = black, 0 = white
} BinaryPixel;

typedef struct {
    const char *filename;
    size_t width;
    size_t height;
    Pixel *color_pixels;
    GrayPixel *gray_pixels;
    BinaryPixel *binary_pixels;
} Image;

enum image_type {
    COLOR,
    GRAY,
    BINARY,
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
 *      Description: Compute the gray pixels of an image from its color pixels
 *
 *      Arguments:
 *          image: the image to convert (color_pixels must be set)
 *
 *      Return:
 *          0: if success
 *          -1: if fail
 *
 */
int image_to_gray(Image *image);

/*
 *
 *      Function gray_image_to_binary
 *
 *      Description: Convert the gray pixels of an image into binary pixels
 *                   using Sauvola's local threshold
 *
 *      Arguments:
 *          image: the image to convert (gray_pixels must be set)
 *
 *      Return:
 *          0: if success
 *          -1: if fail
 *
 */
int gray_image_to_binary(Image *image);

/*
 *
 *      Function gray_image_to_array
 *
 *      Description: Convert the gray pixels of an image into an array
 *                   of shape (height, width)
 *
 *      Arguments:
 *          image: the image to convert (gray_pixels must be set)
 *
 *      Return:
 *          array: if success
 *          NULL: if fail
 *
 */
array *gray_image_to_array(Image *image);

/*
 *
 *      Function save_image
 *
 *      Description: Save an image to a PNG file
 *
 *      Arguments:
 *          image: the image to save
 *          filename: path of the PNG file to write
 *          image_type: COLOR to save color_pixels, GRAY to save gray_pixels,
 *                      BINARY to save binary_pixels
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
 *      Description: Free an image and its pixel buffers
 *
 *      Arguments:
 *          image: the image to free
 *
 */
void free_image(Image *image);

#endif // PREPROCESSING_H
