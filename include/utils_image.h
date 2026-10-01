#ifndef LOAD_IMAGE_H
#define LOAD_IMAGE_H
#include <SDL2/SDL.h>
#include <SDL2/SDL_image.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stddef.h>

typedef struct { 
    unsigned char r, g, b, a; 
} Pixel;

typedef struct {
    size_t width;
    size_t height;
    Pixel *pixels;
} Image;

typedef struct {
    unsigned char gray;
} GrayPixel;

typedef struct {
    size_t width;
    size_t height;
    GrayPixel *pixels;
} GrayImage;

Image *load_image(const char *filename);

void image_to_gray(Image *image);

int save_image(Image *image, const char *filename);

#endif // LOAD_IMAGE_H