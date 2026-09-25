#include <stdio.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include "../include/preprocessing_utils.h"
#include <SDL2/SDL.h>
#include <SDL2/SDL_image.h>
#include <stdio.h>



/*Image *create_image(
    int width,
    int height,
    char mnumber[2],
    int maxcolor,
    enum image_type image_type,
    void *pixels
) {
    Image *image = malloc(sizeof(Image));
    if (!image) return NULL;
    image->width = width;
    image->height = height;
    image->mnumber[0] = mnumber[0];
    image->mnumber[1] = mnumber[1];
    image->maxcolor = maxcolor;
    image->image_type = image_type;
    if (image_type == GRAY) {
        image->gray_pixels = (struct gray_pixel*)pixels;
    } else if (image_type == COLOR) {
        image->color_pixels = (struct colored_pixel*)pixels;
    }
    return image;
}

void free_image(Image *image) {
    if (image->image_type == GRAY) {
        free(image->gray_pixels);
    } else if (image->image_type == COLOR) {
        free(image->color_pixels);
    }
    free(image);
}


Image *load_image(char *file_name) {
    FILE *fp = file_name == NULL ? stdin : fopen(file_name, "r");

    if (fp == NULL) {
        perror("fopen");
        return NULL;
    }

    char magic[3];
    struct colored_pixel *pixels = malloc(sizeof(struct colored_pixel))

    if (img == NULL) {
        if (fp != stdin)
            fclose(fp);
        return NULL;
    }

    if (fscanf(fp, "%2s", magic) != 1 ||
        magic[0] != 'P' || magic[1] != '3') {
        fprintf(stderr, "Format PPM unsupported\n");
        free(img);
        if (fp != stdin)
            fclose(fp);
        return NULL;
    }

    if (fscanf(fp, "%d %d", &img->width, &img->height) != 2 ||
        img->width <= 0 || img->height <= 0) {
        fprintf(stderr, "Dimensions invalides\n");
        free(img);
        if (fp != stdin)
            fclose(fp);
        return NULL;
    }

    if (fscanf(fp, "%d", &img->maxcolor) != 1) {
        fprintf(stderr, "Valeur maximale invalide\n");
        free(img);
        if (fp != stdin)
            fclose(fp);
        return NULL;
    }

    size_t count = (size_t)img->width * (size_t)img->height;
    img->matrix = malloc(count * sizeof(*img->matrix));

    if (img->matrix == NULL) {
        free(img);
        if (fp != stdin)
            fclose(fp);
        return NULL;
    }

    for (size_t i = 0; i < count; i++) {
        if (fscanf(fp, "%u %u %u",
                   &img->matrix[i].r,
                   &img->matrix[i].g,
                   &img->matrix[i].b) != 3) {
            fprintf(stderr, "Pixel invalide à l'indice %zu\n", i);
            free(img->matrix);
            free(img);
            if (fp != stdin)
                fclose(fp);
            return NULL;
        }
    }

    if (fp != stdin)
        fclose(fp);

    return img;


}


struct colored_image *read_image(char *file_name) {
    unsigned char magic[SIZE];
    FILE *file = fopen(file_name, "rb");

    if (!file || fread(magic, 1, SIZE, file) != SIZE) {
        fprintf(stderr, "Failure to read file magic.\n");
        return 1;
    }

    Decimal
    for (size_t i = 0; i < SIZE; i++)
        printf("%d ", magic[i]);
    printf("\n");

    Hexadecimal
    for (size_t i = 0; i < SIZE; i++)
        printf("%02X ", magic[i]);
    printf("\n");

    fclose(file);
}

struct gray_image *to_gray(struct colored_image *colored_image) {
    struct gray_image *res = malloc(sizeof(struct gray_image));
    unsigned int r;
    unsigned int g;
    unsigned int b;

    res->width = colored_image->width;
    res->height = colored_image->height;
    res->mnumber[0] = 'P';
    res->mnumber[1] = '5';
    res->maxcolor = colored_image->maxcolor;
    res->matrix = malloc(res->width * res->height * sizeof(struct gray_pixel));

    for (int i = 0; i < colored_image->width * colored_image->height; i++) {
        r = colored_image->matrix[i].r;
        g = colored_image->matrix[i].g;
        b = colored_image->matrix[i].b;

        struct gray_pixel gray_pixel;
        gray_pixel.gray = (299 * r + 587 * g + 114 * b) / 1000;

        res->matrix[i] = gray_pixel;
    }

    return res;
    
}

int write_gray_image(const struct gray_image *img, const char *file_name)
{
    if (img == NULL || file_name == NULL)
        return -1;

    FILE *fp = fopen(file_name, "w");
    if (fp == NULL) {
        perror("fopen");
        return -1;
    }

    fprintf(fp, "P5\n");
    fprintf(fp, "%d %d\n", img->width, img->height);
    fprintf(fp, "%d\n", img->maxcolor);

    for (int i = 0; i < img->height; i++) {
        for (int j = 0; j < img->width; j++) {
            fprintf(fp, "%u ", img->matrix[i * img->width + j].gray);
        }
        fprintf(fp, "\n");
    }

    fclose(fp);
    return 0;
}
*/
int main(void) {
    SDL_Surface *image = IMG_Load("test.png");
    if (image == NULL) {
        fprintf(stderr, "Erreur de chargement : %s\n", IMG_GetError());
        // gérer l'erreur
    }
    printf("%d", image->pixels);

    return 0;
    /*struct colored_image *colored_image = read_image("image.ppm");
    struct gray_image *gray_image = to_gray(colored_image);

    for (int i = 0; i < colored_image->height; i++) {
        for (int j = 0; j < colored_image->width; j++) {
            printf("(%d, %d, %d) ", colored_image->matrix[i * colored_image->width + j].r,
                colored_image->matrix[i * colored_image->width + j].g,
                colored_image->matrix[i * colored_image->width + j].b);
        }
        printf("\n");
    }

    write_gray_image(gray_image, "gray_image.pgm");

    free(colored_image);
    free(colored_image->matrix);
    free(gray_image);
    free(gray_image->matrix);

    return 0;*/
}