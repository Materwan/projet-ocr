#ifndef IMAGE_H
#define IMAGE_H

#include <common/matrix.h>

#include <SDL2/SDL.h>
#include <SDL2/SDL_image.h>

#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <stddef.h>
#include <stdbool.h>
#include <math.h>

#define SAUVOLA_RADIUS 7
#define SAUVOLA_K 0.1
#define SAUVOLA_R 128.0

typedef struct { unsigned char r, g, b, a; } ColoredPixel;

typedef struct { unsigned char gray; } GrayPixel;

// black = true for a black pixel, false for a white one
typedef struct { bool black; } BinaryPixel;

typedef enum {
    COLOR,
    GRAY,
    BINARY
} image_type;

typedef struct {
    const char *filename; // NULL if no file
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
 *      Function gray_image_to_binary_k
 *
 *      Description: Same as gray_image_to_binary, with a chosen Sauvola k
 *
 *      Arguments:
 *          image: the image to convert (gray_pixels must be set)
 *          k: the higher it is, the fewer black pixels
 *
 *      Return:
 *          0: if success
 *          -1: if fail
 *
 */
int gray_image_to_binary_k(Image *image, double k);

/*
 *
 *      Function save_image
 *
 *      Description: Save an image to a file
 *
 *      Arguments:
 *          image: pointer to the image to save
 *          filename: path to the output file
 *          image_type: COLOR, GRAY or BINARY, the representation to save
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
 *      Function binary_image_to_matrix
 *
 *      Description: Convert the binary pixels of an image to a matrix
 *
 *      Arguments:
 *          image: pointer to the image to convert
 *
 *      Return:
 *          matrix*: if success
 *          NULL: if fail
 *
 */
matrix *binary_image_to_matrix(Image *image);

/*
 *
 *      Function rotate_image
 *
 *      Description: Rotate the image by an angle in degrees
 *                   (clockwise on screen).
 *                   Gray and binary pixels are freed after a rotation.
 *
 *      Arguments:
 *          image: pointer to the image to rotate
 *          angle: rotation angle in degrees
 *
 *      Return:
 *          0: if success
 *          -1: if fail
 *
 */
int rotate_image(Image *image, float angle);

#endif
