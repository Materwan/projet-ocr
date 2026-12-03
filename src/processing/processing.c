#include <processing/crop.h>

#define LETTER_MARGIN 5

/*
 *      Processing pipeline: image -> grayscale -> binary -> cells of the grid
 *      -> image with a red square around each letter.
 *
 *      Usage: processing <input image> <output image>
 */
int pipeline(char *input, char *output) {
    int ret = 1;
    Image *image = NULL;
    array *binary = NULL;
    Grid *grid = NULL;
    size_t size = 0;
    ColoredPixel red = { .r = 255, .g = 0, .b = 0, .a = 255 };

    // load and binarize the image
    image = load_image(input);
    if (!image) return ret;
    if (image_to_gray(image) || gray_image_to_binary(image)) {
        goto cleanup;
    }

    // detect the cells of the grid, then keep the grid lines out of them
    binary = binary_image_to_array(image);
    if (!binary) goto cleanup;
    grid = workflow(image, 10, 200);
    if (!grid) {
        fprintf(stderr, "No grid found in %s\n", input);
        free_array(binary);
        free_image(image);
        return ret;
    }

    // Add a red rectangle around the letter of the grid
    for (size_t row = 0; row < grid->height; row++) {
        for (size_t col = 0; col < grid->width; col++) {
            Rect cell = grid->rectangles[row][col];

            for (size_t x = cell.x; x < cell.x + cell.w; x++) {
                image->color_pixels[x * image->width + cell.y] = red;
                image->color_pixels[x * image->width + cell.y +
                    cell.h - 1] = red;
            }
            for (size_t y = cell.y; y < cell.y + cell.h; y++) {
                image->color_pixels[cell.x * image->width + y] = red;
                image->color_pixels[(cell.x + cell.w - 1) *
                    image->width + y] = red;
            }
        }
    }

    if (save_image(image, output, COLOR)) {
        goto cleanup;
    }
    printf("%zu letters detected, saved at %s\n", size, output);
    ret = 0;

cleanup:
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
