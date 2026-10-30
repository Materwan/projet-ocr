#include "../include/crop.h"

#define LETTER_MARGIN 5

/*
 *      Processing pipeline: image -> grayscale -> binary -> cells of the grid
 *      -> image with a red square around each letter.
 *
 *      Usage: processing <input image> <output image>
 */
int main(int argc, char *argv[]) {
    if (argc != 3) {
        fprintf(stderr, "Usage: %s <input image> <output image>\n", argv[0]);
        return 1;
    }

    int ret = 1;
    Image *image = NULL;
    array *binary = NULL;
    Grid *grid = NULL;
    ColoredPixel red = { .r = 255, .g = 0, .b = 0, .a = 255 };

    // load and binarize the image
    image = load_image(argv[1]);
    if (!image) return ret;
    if (image_to_gray(image) || gray_image_to_binary(image)) {
        free_image(image);
        return ret;
    }

    // detect the cells of the grid, then keep the grid lines out of them
    binary = binary_image_to_array(image);
    if (!binary) {
        free_image(image);
        return ret;
    }
    grid = get_grid(binary);
    if (!grid) {
        fprintf(stderr, "No grid found in %s\n", argv[1]);
        free_array(binary);
        free_image(image);
        return ret;
    }
    if (shrink_rectangles(grid, LETTER_MARGIN)) {
        fprintf(stderr, "Cells too small for a margin of %d\n", LETTER_MARGIN);
        free_array(binary);
        free_image(image);
        if (grid) {
            for (size_t row = 0; row < grid->height; row++)
                free(grid->rectangles[row]);
            free(grid->rectangles);
            free(grid);
        }
        return ret;
    }

    // red square around each letter
    for (size_t row = 0; row < grid->height; row++) {
        for (size_t col = 0; col < grid->width; col++) {
            Rect cell = grid->rectangles[row][col];

            for (size_t x = cell.x; x < cell.x + cell.w; x++) {
                image->color_pixels[cell.y * image->width + x] = red;
                image->color_pixels[(cell.y + cell.h - 1) *
                    image->width + x] = red;
            }
            for (size_t y = cell.y; y < cell.y + cell.h; y++) {
                image->color_pixels[y * image->width + cell.x] = red;
                image->color_pixels[y * image->width + cell.x +
                    cell.w - 1] = red;
            }
        }
    }

    if (save_image(image, argv[2], COLOR)) {
        free_array(binary);
        free_image(image);
        if (grid) {
            for (size_t row = 0; row < grid->height; row++)
                free(grid->rectangles[row]);
            free(grid->rectangles);
            free(grid);
        }
        return ret;
    }
    printf("%zu x %zu letters detected, saved at %s\n",
        grid->width, grid->height, argv[2]);
    ret = 0;

    free_array(binary);
    free_image(image);
    if (grid) {
        for (size_t row = 0; row < grid->height; row++)
            free(grid->rectangles[row]);
        free(grid->rectangles);
        free(grid);
    }

    return ret;
}
