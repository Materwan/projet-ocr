#include "../include/image.h"
#include <SDL2/SDL.h>
#include <SDL2/SDL_image.h>

#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <stddef.h>

Image *load_image(const char *filename)
{
    SDL_Surface *loaded = IMG_Load(filename);
    if (loaded == NULL)
    {
        fprintf(stderr, "IMG_Load: %s\n", IMG_GetError());
        return NULL;
    }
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
    image->filename = filename;
    image->gray_pixels = NULL;
    image->color_pixels = malloc(image->height * image->width * sizeof(ColoredPixel));
    if (image->color_pixels == NULL)
    {
        free(image);
        SDL_FreeSurface(surf);
        return NULL;
    }
    if (SDL_LockSurface(surf) != 0)
    {
        fprintf(stderr, "SDL_LockSurface: %s\n", SDL_GetError());
        free(image->color_pixels);
        free(image);
        SDL_FreeSurface(surf);
        return NULL;
    }
    for (size_t y = 0; y < (size_t)surf->h; y++)
    {
        ColoredPixel *dst = image->color_pixels + y * (size_t)surf->w;
        const unsigned char *src = (const unsigned char *)surf->pixels
                                 + y * (size_t)surf->pitch;
        for (size_t x = 0; x < (size_t)surf->w; x++)
        {
            Uint32 pixel_value;
            Uint8 r, g, b, a;
            memcpy(&pixel_value, src + x * sizeof(pixel_value),
                sizeof(pixel_value));
            SDL_GetRGBA(pixel_value, surf->format, &r, &g, &b, &a);
            dst[x].r = r;
            dst[x].g = g;
            dst[x].b = b;
            dst[x].a = a;
        }
    }
    SDL_UnlockSurface(surf);
    SDL_FreeSurface(surf);
    return image;
}

int image_to_gray(Image *image)
{
    if (image == NULL || image->color_pixels == NULL)
        return -1;
    size_t n = image->width * image->height;
    if (image->gray_pixels == NULL)
    {
        image->gray_pixels = malloc(n * sizeof(*image->gray_pixels));
        if (image->gray_pixels == NULL)
            return -1;
    }
    for (size_t i = 0; i < n; i++)
    {
        const ColoredPixel *p = &image->color_pixels[i];
        image->gray_pixels[i].gray = (unsigned int)(0.299 * p->r
            + 0.587 * p->g + 0.114 * p->b + 0.5);
    }
    return 0;
}

int save_image(Image *image, const char *filename, image_type image_type)
{
    if (image == NULL || filename == NULL)
        return -1;
    if (image_type != COLOR && image_type != GRAY)
        return -1;
    if ((image_type == COLOR && image->color_pixels == NULL)
        || (image_type == GRAY && image->gray_pixels == NULL))
        return -1;
    SDL_Surface *surf = SDL_CreateRGBSurfaceWithFormat(
        0, (int)image->width, (int)image->height, 32,
        SDL_PIXELFORMAT_RGBA32);
    if (surf == NULL)
    {
        fprintf(stderr, "SDL_CreateRGBSurface: %s\n", SDL_GetError());
        return -1;
    }
    if (SDL_LockSurface(surf) != 0)
    {
        fprintf(stderr, "SDL_LockSurface: %s\n", SDL_GetError());
        SDL_FreeSurface(surf);
        return -1;
    }
    for (size_t y = 0; y < image->height; y++)
    {
        Uint32 *dst = (Uint32 *)((Uint8 *)surf->pixels + y * surf->pitch);
        for (size_t x = 0; x < image->width; x++)
        {
            size_t index = y * image->width + x;
            if (image_type == COLOR)
            {
                ColoredPixel pixel = image->color_pixels[index];
                dst[x] = SDL_MapRGBA(surf->format, pixel.r, pixel.g,
                    pixel.b, pixel.a);
            }
            else
            {
                unsigned int gray = image->gray_pixels[index].gray;
                dst[x] = SDL_MapRGBA(surf->format, gray, gray, gray, 255);
            }
        }
    }
    SDL_UnlockSurface(surf);
    int ret = IMG_SavePNG(surf, filename);
    SDL_FreeSurface(surf);
    if (ret != 0)
    {
        fprintf(stderr, "IMG_SavePNG: %s\n", IMG_GetError());
        return -1;
    }
    return 0;
}

void free_image(Image *image)
{
    if (image == NULL)
        return;
    if (image->color_pixels != NULL)
        free(image->color_pixels);
    if (image->gray_pixels != NULL)
        free(image->gray_pixels);
    if (image->binary_pixels != NULL)
        free(image->binary_pixels);
    free(image);
}

array *gray_image_to_array(Image *image)
{
    if (image == NULL || image->gray_pixels == NULL)
        return NULL;
    size_t *shape = malloc(2 * sizeof(*shape));
    if (shape == NULL)
    {
        return NULL;
    }
    shape[0] = image->height;
    shape[1] = image->width;
    array *res = create_array(shape, 2);
    if (res == NULL)
    {
        free(shape);
        return NULL;
    }
    size_t n = image->width * image->height;
    for (size_t i = 0; i < n; i++){
        res->values[i] = (double)image->gray_pixels[i].gray;
    }
    return res;
}
