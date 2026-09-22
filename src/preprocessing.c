#include <stdio.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

struct colored_pixel {
    unsigned int r,g,b;
};

struct gray_pixel {
    unsigned int gray;
};

struct colored_image {
    int width, height;
    char mnumber[2];
    int maxcolor;
    struct colored_pixel *matrix;
};

struct gray_image {
    int width, height;
    char mnumber[2];
    int maxcolor;
    struct gray_pixel *matrix;
};

struct colored_image *read_image(char *file_name) {
    unsigned char magic[SIZE];
    FILE *file = fopen(file_name, "rb");

    if (!file || fread(magic, 1, SIZE, file) != SIZE) {
        fprintf(stderr, "Failure to read file magic.\n");
        return 1;
    }

    /* Decimal */
    for (size_t i = 0; i < SIZE; i++)
        printf("%d ", magic[i]);
    printf("\n");

    /* Hexadecimal */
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

int main(void) {
    struct colored_image *colored_image = read_image("image.ppm");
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

    return 0;
}