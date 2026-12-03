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
    //Letter_Groups *letters = NULL;
    size_t size = 0;
    /*ColoredPixel colors[6];
    ColoredPixel color1 = { .r = 255, .g = 0, .b = 0, .a = 255 };
    ColoredPixel color2 = { .r = 0, .g = 255, .b = 0, .a = 255 };
    ColoredPixel color3 = { .r = 0, .g = 0, .b = 255, .a = 255 };
    ColoredPixel color4 = { .r = 255, .g = 255, .b = 0, .a = 255 };
    ColoredPixel color5 = { .r = 255, .g = 0, .b = 255, .a = 255 };
    ColoredPixel color6 = { .r = 0, .g = 255, .b = 255, .a = 255 };

    colors[0] = color1;
    colors[1] = color2;
    colors[2] = color3;
    colors[3] = color4;
    colors[4] = color5;
    colors[5] = color6;
    */
    // load and binarize the image
    image = load_image(input);
    if (!image) return ret;
    if (image_to_gray(image) || gray_image_to_binary(image)) {
        goto cleanup;
    }

    // detect the cells of the grid, then keep the grid lines out of them
    binary = binary_image_to_array(image);
    if (!binary) goto cleanup;
    //letters = test(image, &size);
    //if (!letters) goto cleanup;
    grid = workflow(image, 10, 200);
    if (!grid) {
        fprintf(stderr, "No grid found in %s\n", input);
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
    /*size_t i = 0;
    Letter_Groups *tmp_group = letters;
    while (tmp_group) {
        List_letters *tmp_list = tmp_group->group;
        while (tmp_list) {
            Rect cell = *(tmp_list->letter.rectangle);
            // get_letter stores row/column coordinates and inclusive extents.
            if (cell.x >= image->height || cell.y >= image->width
                || cell.w >= image->height - cell.x
                || cell.h >= image->width - cell.y) {
                fprintf(stderr, "Letter rectangle is outside the image\n");
                goto cleanup;
            }
            size_t bottom = cell.x + cell.w;
            size_t right = cell.y + cell.h;
            for (size_t col = cell.y; col <= right; col++) {
                image->color_pixels[cell.x * image->width + col] =
                colors[i % 6];
                image->color_pixels[bottom * image->width + col] =
                colors[i % 6];
            }
            for (size_t row = cell.x; row <= bottom; row++) {
                image->color_pixels[row * image->width + cell.y] =
                colors[i % 6];
                image->color_pixels[row * image->width + right] =
                colors[i % 6];
            }
            tmp_list = tmp_list->next;
        }
        tmp_group = tmp_group->next;
        i++;
    }*/
    /*for (size_t i = 0; i < size; i++) {
        Rect cell = *(letters[i].rectangle);
        // get_letter stores row/column coordinates and inclusive extents.
        if (cell.x >= image->height || cell.y >= image->width
            || cell.w >= image->height - cell.x
            || cell.h >= image->width - cell.y) {
            fprintf(stderr, "Letter rectangle is outside the image\n");
            goto cleanup;
        }
        size_t bottom = cell.x + cell.w;
        size_t right = cell.y + cell.h;
        for (size_t col = cell.y; col <= right; col++) {
            image->color_pixels[cell.x * image->width + col] = red;
            image->color_pixels[bottom * image->width + col] = red;
        }
        for (size_t row = cell.x; row <= bottom; row++) {
            image->color_pixels[row * image->width + cell.y] = red;
            image->color_pixels[row * image->width + right] = red;
        }
    }*/
    /*for (size_t row = 0; row < grid->height; row++) {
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
    }*/

    if (save_image(image, output, COLOR)) {
        goto cleanup;
    }
    printf("%zu letters detected, saved at %s\n", size, output);
    ret = 0;

cleanup:
    // destroy_letters(letters, size);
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
