#include <processing/processing.h>

#include <sys/stat.h>


// Add a red rectangle around one letter
// rect: x = column, y = row, w = width, h = height
// The frame is drawn on the outer pixels of rect, so that it stays inside
// the image when a letter touches its border
static void draw_rectangle_on_image(Image *image, Rect rect) {
    size_t right = rect.x + rect.w - 1;
    size_t bottom = rect.y + rect.h - 1;
    for (size_t y = rect.y; y <= bottom; y++) {
        image->color_pixels[y * image->width + rect.x] = RED;
        image->color_pixels[y * image->width + right] = RED;
    }
    for (size_t x = rect.x; x <= right; x++) {
        image->color_pixels[rect.y * image->width + x] = RED;
        image->color_pixels[bottom * image->width + x] = RED;
    }
}


// Add a red rectangle around the letter of the grid and of the words
void draw_detection(Image *image, Grid *grid, Words_to_Search *words) {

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


int process_image(char *input, char *output, size_t *size) {
    int ret = 1;
    Image *image = NULL;
    Grid *grid = NULL;
    Words_to_Search *words = NULL;
    *size = 0;

    load_general_model("./model");

    // load the image, straighten it, then binarize it
    image = load_image(input);
    if (!image) return ret;
    if (deskew_image(image, NULL)) {
        goto cleanup;
    }
    if (image_to_gray(image) || gray_image_to_binary(image)) {
        goto cleanup;
    }

    // detect the cells of the grid and the words to search
    if (!workflow(image, &grid, &words, 10, 200, size)) {
        fprintf(stderr, "No grid found in %s\n", input);
        free_image(image);
        return ret;
    }

    draw_detection(image, grid, words);

    // Save the cut letters in letters/<input name>/
    const char *name = strrchr(input, '/');
    char folder[512];
    snprintf(folder, sizeof(folder), "letters/%s", name ? name + 1 : input);
    mkdir("letters", 0755);
    if (save_letters(image, grid, words, folder))
        fprintf(stderr, "Letters not saved in %s\n", folder);
    else
        printf("Letters saved in %s\n", folder);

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
    free_words_to_search(words);
    free_letter_grid(grid);

    free_general_model();

    return ret;
}
