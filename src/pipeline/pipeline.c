#include <pipeline/pipeline.h>
#include <processing/processing.h>

#include <stdlib.h>
#include <string.h>


static void free_strings(char **letters, size_t count) {
    if (!letters) return;
    for (size_t i = 0; i < count; i++)
        free(letters[i]);
    free(letters);
}


int pipeline_init(const char *model_path) {
    // load_general_model returns 1 when it loads the model
    return load_general_model(model_path) == 1 ? 0 : 1;
}


void pipeline_free(void) {
    free_general_model();
}


PipelineError detect(const char *path, Detection *out) {
    memset(out, 0, sizeof(*out));

    Image *image = load_image(path);
    if (!image) return ERR_NO_IMAGE_DETECT;

    PipelineError ret = detect_image(image, out);
    free_image(image);
    return ret;
}


PipelineError detect_image(const Image *source, Detection *out) {
    memset(out, 0, sizeof(*out));

    // The steps below modify the image: work on a copy
    Image *image = copy_image(source);
    if (!image) return ERR_NO_IMAGE_DETECT;

    Grid *grid = NULL;
    Words_to_Search *words = NULL;
    char **grid_letters = NULL;
    char **words_letters = NULL;
    size_t nb_letter = 0;
    PipelineError ret = ERR_NO_IMAGE_DETECT;

    if (deskew_image(image, NULL)
        || image_to_gray(image) || gray_image_to_binary(image))
        goto cleanup;
    if (!workflow(image, &grid, &words, 10, 200, &nb_letter)) {
        ret = ERR_NO_GRID_DETECT;
        goto cleanup;
    }

    draw_detection(image, grid, words);
    letter_recognition(image, grid, words, &grid_letters, &words_letters);
    if (!grid_letters || !words_letters) {
        ret = ERR_NO_LETTER_DETECT;
        goto cleanup;
    }

    // Keep the position of every cell, to draw the solution on the image
    out->cells = malloc(grid->height * grid->width * sizeof(Rect));
    if (!out->cells) {
        ret = ERR_NO_LETTER_DETECT;
        goto cleanup;
    }
    for (size_t row = 0; row < grid->height; row++)
        memcpy(out->cells + row * grid->width, grid->rectangles[row],
            grid->width * sizeof(Rect));

    out->grid = grid_letters;
    out->rows = grid->height;
    out->cols = grid->width;
    out->words = words_letters;
    out->nb_words = words->nb_words;
    out->annotated = image;
    image = NULL;
    grid_letters = NULL;
    words_letters = NULL;
    ret = OK;

cleanup:
    free_strings(grid_letters, grid ? grid->height : 0);
    free_strings(words_letters, words ? words->nb_words : 0);
    free_words_to_search(words);
    free_letter_grid(grid);
    if (image)  // NULL when it was handed over to out->annotated
        free_image(image);
    return ret;
}


void free_detection(Detection *d) {
    free_strings(d->grid, d->rows);
    free_strings(d->words, d->nb_words);
    free(d->cells);
    if (d->annotated)
        free_image(d->annotated);
    memset(d, 0, sizeof(*d));
}


const char *pipeline_error_message(PipelineError err) {
    switch (err) {
    case OK:                   return "OK";
    case ERR_NO_IMAGE_DETECT:  return "IMAGE ILLISIBLE";
    case ERR_NO_GRID_DETECT:   return "AUCUNE GRILLE TROUVEE";
    case ERR_NO_LETTER_DETECT: return "LETTRES NON RECONNUES";
    case ERR_SAVE:             return "ECHEC DE LA SAUVEGARDE";
    }
    return "ERREUR INCONNUE";
}
