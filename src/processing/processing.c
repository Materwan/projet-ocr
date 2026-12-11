#include <processing/processing.h>


// Add a red rectangle around one letter
// rect: x = column, y = row, w = width, h = height
static void draw_rectangle_on_image(Image *image, Rect rect) {
    for (size_t y = rect.y; y < rect.y + rect.h; y++) {
        image->color_pixels[y * image->width + rect.x] = RED;
        image->color_pixels[y * image->width + rect.x + rect.w] = RED;
    }
    for (size_t x = rect.x; x < rect.x + rect.w; x++) {
        image->color_pixels[rect.y * image->width + x] = RED;
        image->color_pixels[(rect.y + rect.h) * image->width + x] = RED;
    }
}


// Add a red rectangle around the letter of the grid and of the words
static void draw_retangles_on_image(Image *image, Grid *grid,
    Words_to_Search *words) {

    for (size_t row = 0; row < grid->height; row++) {
        for (size_t col = 0; col < grid->width; col++)
            draw_rectangle_on_image(image, grid->rectangles[row][col]);
    }

    for (size_t i = 0; i < words->nb_words; i++) {
        for (size_t j = 0; j < words->len_word[i]; j++)
            draw_rectangle_on_image(image, words->rectangles[i][j]);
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


static void print_words(char **char_grid, Words_to_Search *words) {
    for (size_t row = 0; row < words->nb_words; row++) {
        for (size_t col = 0; col < words->len_word[row]; col++) {
            printf("%c ", char_grid[row][col]);
        }
        printf("\n");
    }
}


int pipeline(char *input, char *output, size_t *size) {
    int ret = 1;
    Image *image = NULL;
    Grid *grid = NULL;
    Words_to_Search *words = NULL;
    *size = 0;

    load_general_model("./model");

    // load and binarize the image
    image = load_image(input);
    if (!image) return ret;
    if (image_to_gray(image) || gray_image_to_binary(image)) {
        goto cleanup;
    }

    // detect the cells of the grid and the words to search
    if (!workflow(image, &grid, &words, 20, 10, 200, size)) {
        fprintf(stderr, "No grid found in %s\n", input);
        free_image(image);
        return ret;
    }

    draw_retangles_on_image(image, grid, words);

    // Get letter, print and free
    char **grid_letters;
    char **words_letters;
    letter_recognition(image, grid, words, &grid_letters, &words_letters);
    print_grid(grid_letters, grid);
    print_words(words_letters, words);
    for (size_t row = 0; row < grid->height; row++)
        free(grid_letters[row]);
    free(grid_letters);
    for (size_t row = 0; row < words->nb_words; row++)
        free(words_letters[row]);
    free(words_letters);

    // Save the modifed image
    if (save_image(image, output, COLOR)) {
        goto cleanup;
    }

    ret = 0;

cleanup:
    free_image(image);
    free_word_to_search(words);
    if (grid) {
        for (size_t row = 0; row < grid->height; row++)
            free(grid->rectangles[row]);
        free(grid->rectangles);
        free(grid);
    }

    free_general_model();

    return ret;
}
