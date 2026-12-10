#include <processing/processing.h>


// Add a red rectangle around the letter of the grid
static void draw_retangles_on_image(Image *image, Grid *grid) {

    for (size_t row = 0; row < grid->height; row++) {
        for (size_t col = 0; col < grid->width; col++) {
            Rect cell = grid->rectangles[row][col];

            // cell: x = column, y = row, w = width, h = height
            for (size_t y = cell.y; y < cell.y + cell.h; y++) {
                image->color_pixels[y * image->width + cell.x] = RED;
                image->color_pixels[y * image->width + cell.x +
                    cell.w] = RED;
            }
            for (size_t x = cell.x; x < cell.x + cell.w; x++) {
                image->color_pixels[cell.y * image->width + x] = RED;
                image->color_pixels[(cell.y + cell.h) *
                    image->width + x] = RED;
            }
        }
    }
}


static void print_grid(char **char_grid, Grid *grid) {
    for (size_t row = 0; row < grid->height; row++) {
        for (size_t col = 0; col < grid->width; col++) {
            printf("%c ", char_grid[row][col]);
        }
        printf("\n");
    }
}


int pipeline(char *input, char *output, size_t *size) {
    int ret = 1;
    Image *image = NULL;
    Grid *grid = NULL;
    *size = 0;

    load_general_model("./model");

    // load and binarize the image
    image = load_image(input);
    if (!image) return ret;
    if (image_to_gray(image) || gray_image_to_binary(image)) {
        goto cleanup;
    }

    // detect the cells of the grid, then keep the grid lines out of them
    grid = workflow(image, 20, 10, 200, size);
    if (!grid) {
        fprintf(stderr, "No grid found in %s\n", input);
        free_image(image);
        return ret;
    }

    draw_retangles_on_image(image, grid);

    // Get letter, print and free
    char **res = letter_recognition(image, grid);
    print_grid(res, grid);
    for (size_t row = 0; row < grid->height; row++)
        free(res[row]);
    free(res);

    // Save the modifed image
    if (save_image(image, output, COLOR)) {
        goto cleanup;
    }

    ret = 0;

cleanup:
    free_image(image);
    if (grid) {
        for (size_t row = 0; row < grid->height; row++)
            free(grid->rectangles[row]);
        free(grid->rectangles);
        free(grid);
    }

    free_general_model();

    return ret;
}
