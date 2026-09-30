include\utils_image.h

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


------------------------------------------------------------------------------

src\utils_image.c


#include "../include/utils_image.h"
#include <SDL2/SDL.h>
#include <SDL2/SDL_image.h>

Image *load_image(const char *filename)
{
    SDL_Surface *loaded = IMG_Load(filename); // TESTER FORMAT FILENAME AME
    if (loaded == NULL)
    {
        fprintf(stderr, "IMG_Load: %s\n", IMG_GetError());
        return NULL;
    }
    // Force R,G,B,A (1 octet chacun, dans cet ordre en mÃ©moire)
    SDL_Surface *surf = SDL_ConvertSurfaceFormat(loaded, SDL_PIXELFORMAT_RGBA32, 0);
    SDL_FreeSurface(loaded);
    if (surf == NULL)
    {
        fprintf(stderr, "SDL_Convert: %s\n", SDL_GetError());
        return NULL;
    }
    Image *image = malloc(sizeof(Image));
    if (image == NULL)
    {
        SDL_FreeSurface(surf);
        return NULL;
    }
    image->height = surf->h;
    image->width = surf->w;
    image->pixels = malloc(image->height * image->width * sizeof(Pixel));
    if (image->pixels == NULL)
    {
        free(image);
        SDL_FreeSurface(surf);
        return NULL;
    }
    for (size_t y = 0; y < (size_t)surf->h; y++)
    {
        Pixel *dst = image->pixels + y * surf->w;
        const unsigned char *src = (const unsigned char *)surf->pixels
                                + y * surf->pitch;
        memcpy(dst, src, surf->w * sizeof(Pixel));
    }
    SDL_FreeSurface(surf);
    return image;
}

void image_to_gray(Image *image)
{
    size_t n = image->width * image->height;
    for (size_t i = 0; i < n; i++)
    {
        Pixel *p = &image->pixels[i];
        unsigned char g = (unsigned char)(0.299 * p->r + 0.587 * p->g
                                          + 0.114 * p->b + 0.5);
        p->r = g;
        p->g = g;
        p->b = g;
    }
}

int save_image(Image *image, const char *filename)
{
    // Surface qui *emprunte* les pixels de l'Image (pas de copie)
    SDL_Surface *surf = SDL_CreateRGBSurfaceWithFormatFrom(
        image->pixels, image->width, image->height, 32,
        image->width * sizeof(Pixel), SDL_PIXELFORMAT_RGBA32);
    if (surf == NULL)
    {
        fprintf(stderr, "SDL_CreateRGBSurface: %s\n", SDL_GetError());
        return -1;
    }

    int ret = IMG_SavePNG(surf, filename);
    SDL_FreeSurface(surf);
    if (ret != 0)
    {
        fprintf(stderr, "IMG_SavePNG: %s\n", IMG_GetError());
        return -1;
    }
    return 0;
}



// gcc -Wall -Wextra -Werror -g -fsanitize=address src/utils_image.c -o utils_image -lSDL2 -lSDL2_image


------------------------------------------------------------------

projet-ocr\tests\test_utils_image.c

#include "../include/utils_image.h"

int main(void)
{
    Image *image = load_image("pictures/level_1_image_1.png");
    if (image == NULL)
        return 1;

    image_to_gray(image);
    if (save_image(image, "tests/bin/gris.png") != 0)
    {
        free(image->pixels);
        free(image);
        return 1;
    }

    free(image->pixels);
    free(image);
    return 0;
}