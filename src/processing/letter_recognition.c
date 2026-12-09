#include <processing/letter_recognition.h>

const char alphabet[] = "abcdefghijklmnopqrstuvwxyz";

model *general_model = NULL;


int load_general_model(const char *file_path) {
    if (general_model) return -1;
    general_model = load_model(file_path);

    return (general_model != NULL);
}


static char detect_letter_from_image(Image *letter) {
    if (!letter || letter->width != 28 || letter->height != 28) return '\0';

    matrix *m = binary_image_to_matrix(letter);
    m->width = m->width * m->height;
    m->height = 1;

    matrix *res = forward_propagation(general_model, m);

    free_matrix(m);

    float max = 0.0;
    size_t i = 0;
    for (size_t j = 0; j < 26; j++) {
        if (res->values[j] > max) {
            max = res->values[j];
            i = j;
        }
    }

    free_matrix(res);


    return alphabet[i];
}


// res[row][col], same layout as grid->rectangles
static char **detect_letter_from_grid(Image *image, Grid *grid) {
    char **res = malloc(sizeof(char *) * grid->height);
    for (size_t row = 0; row < grid->height; row++) {
        res[row] = malloc(sizeof(char) * grid->width);
        for (size_t col = 0; col < grid->width; col++) {
            Image *im = extract_letter(image, grid->rectangles[row][col]);
            Image *im2 = letter_normalize_size(im);
            res[row][col] = detect_letter_from_image(im2);
            free_image(im2);
            free_image(im);
        }
    }

    return res;
}


char **letter_recognition(Image *image, Grid *grid) {
    return detect_letter_from_grid(image, grid);
}