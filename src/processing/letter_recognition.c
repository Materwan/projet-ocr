#include <processing/letter_recognition.h>

#include <sys/stat.h>

const char alphabet[] = "abcdefghijklmnopqrstuvwxyz";

model *general_model = NULL;


int load_general_model(const char *file_path) {
    if (general_model) return -1;
    general_model = load_model(file_path);

    return (general_model != NULL);
}


void free_general_model(void) {
    destroy_model(general_model);
    general_model = NULL;
}


static matrix *grid_rect_to_matrix(Image *image, Grid *grid) {
    if (!image || !grid) return NULL;

    size_t nb_sample = grid->width * grid->height;
    size_t nb_pixels = LETTER_SIZE * LETTER_SIZE;
    size_t image_byte_size = nb_pixels * sizeof(float);

    matrix *m = create_matrix(nb_pixels, nb_sample);
    if (!m) return NULL;

    for (size_t i = 0; i < nb_sample; i++) {
        size_t row = i / grid->width;
        size_t col = i % grid->width;

        Image *extracted = extract_letter(image, grid->rectangles[row][col]);
        Image *normalized = letter_normalize_size(extracted);

        matrix *image_matrix = binary_image_to_matrix(normalized);

        memcpy(m->values + nb_pixels * i,
               image_matrix->values,
               image_byte_size);

        free_matrix(image_matrix);

        free_image(normalized);
        free_image(extracted);
    }

    return m;
}


static matrix *words_rect_to_matrix(Image *image, Words_to_Search *words) {
    if (!image || !words) return NULL;

    size_t nb_sample = 0;
    for (size_t i = 0; i < words->nb_words; i++)
        nb_sample += words->len_word[i];
    size_t nb_pixels = LETTER_SIZE * LETTER_SIZE;
    size_t image_byte_size = nb_pixels * sizeof(float);

    matrix *m = create_matrix(nb_pixels, nb_sample);
    if (!m) return NULL;

    size_t count = 0;

    for (size_t word_i = 0; word_i < words->nb_words; word_i++) {
        for (size_t rect_i = 0; rect_i < words->len_word[word_i]; rect_i++) {
            Rect rect = words->rectangles[word_i][rect_i];

            Image *extracted = extract_letter(image, rect);
            Image *normalized = letter_normalize_size(extracted);

            matrix *image_matrix = binary_image_to_matrix(normalized);

            memcpy(m->values + nb_pixels * count,
                image_matrix->values,
                image_byte_size);

            free_matrix(image_matrix);

            free_image(normalized);
            free_image(extracted);

            count++;
        }
    }

    return m;
}


static int save_letter(const Image *image, Rect rect, const char *path) {
    Image *letter = extract_letter(image, rect);
    if (!letter) return 1;
    int ret = save_image(letter, path, BINARY) ? 1 : 0;
    free_image(letter);
    return ret;
}


int save_letters(const Image *image, const Grid *grid,
    const Words_to_Search *words, const char *folder) {
    char path[1024];
    mkdir(folder, 0755);    // fails without harm if it already exists

    for (size_t row = 0; row < grid->height; row++)
        for (size_t col = 0; col < grid->width; col++) {
            snprintf(path, sizeof(path), "%s/grid_%02zu_%02zu.png",
                folder, row, col);
            if (save_letter(image, grid->rectangles[row][col], path))
                return 1;
        }

    for (size_t word = 0; word < words->nb_words; word++)
        for (size_t i = 0; i < words->len_word[word]; i++) {
            snprintf(path, sizeof(path), "%s/word_%02zu_%02zu.png",
                folder, word, i);
            if (save_letter(image, words->rectangles[word][i], path))
                return 1;
        }

    return 0;
}


static size_t *argmax(matrix *m) {
    size_t *indexes = malloc(sizeof(size_t) * m->height);

    for (size_t row = 0; row < m->height; row++) {
        float max = 0.0;
        size_t max_i = 0;
        for (size_t col = 0; col < m->width; col++) {
            float elt = *get_matrix_elt(m, col, row);
            if (elt > max) {
                max = elt;
                max_i = col;
            }
        }
        indexes[row] = max_i;
    }

    return indexes;
}


// res[row][col], same layout as grid->rectangles
static char **detect_letter_from_grid(Image *image, Grid *grid) {
    matrix *m = grid_rect_to_matrix(image, grid);
    if (!m) return NULL;

    char **res = malloc(sizeof(char *) * grid->height);
    if (!res) return NULL;

    matrix *y = forward_propagation(general_model, m);
    if (!y) return NULL;

    size_t *indexes = argmax(y);

    for (size_t row = 0; row < grid->height; row++) {
        res[row] = malloc(sizeof(char) * (grid->width + 1));
        for (size_t col = 0; col < grid->width; col++) {
            res[row][col] = alphabet[indexes[row * grid->width + col]];
        }
        res[row][grid->width] = '\0';
    }

    free_matrix(y);
    free(indexes);
    free_matrix(m);

    return res;
}


static char **detect_letter_from_words(Image *image, Words_to_Search *words) {
    matrix *m = words_rect_to_matrix(image, words);
    if (!m) return NULL;

    char **res = malloc(sizeof(char *) * words->nb_words);
    if (!res) return NULL;

    matrix *y = forward_propagation(general_model, m);
    if (!y) return NULL;

    size_t *indexes = argmax(y);
    size_t count = 0;

    for (size_t row = 0; row < words->nb_words; row++) {
        res[row] = malloc(sizeof(char) * (words->len_word[row] + 1));
        for (size_t col = 0; col < words->len_word[row]; col++) {
            res[row][col] = alphabet[indexes[count]];
            count++;
        }
        res[row][words->len_word[row]] = '\0';
    }

    free_matrix(y);
    free(indexes);
    free_matrix(m);

    return res;
}


int letter_recognition(
    Image *image,
    Grid *grid,
    Words_to_Search *words,
    char ***grid_letters,
    char ***words_letters
) {
    *grid_letters = detect_letter_from_grid(image, grid);
    *words_letters = detect_letter_from_words(image, words);
    return 0;
}