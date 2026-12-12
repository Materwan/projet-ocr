#include <ai/dataset.h>
#include <processing/crop.h>

#include <dirent.h>
#include <string.h>


static int cmp(const void *a, const void *b) {
    return strcmp(*(char *const *)a, *(char *const *)b);
}


// Smallest rectangle holding all the black pixels, empty if there is none
static Rect ink_bounds(const Image *image) {
    size_t x0 = image->width, y0 = image->height, x1 = 0, y1 = 0;

    for (size_t y = 0; y < image->height; y++) {
        for (size_t x = 0; x < image->width; x++) {
            if (!image->binary_pixels[y * image->width + x].black) continue;
            if (x < x0) x0 = x;
            if (x + 1 > x1) x1 = x + 1;
            if (y < y0) y0 = y;
            if (y + 1 > y1) y1 = y + 1;
        }
    }

    Rect r = { 0, 0, 0, 0 };
    if (x1) r = (Rect){ .x = x0, .y = y0, .w = x1 - x0, .h = y1 - y0 };
    return r;
}


// The letter is framed as at run time: the bounding box of its ink goes
// through letter_normalize_size, whatever the margins of the file
static Image *load_file(const char *path) {

    Image *image = load_image(path);
    image_to_gray(image);
    gray_image_to_binary(image);

    // a blank file is kept as it is
    Image *letter = extract_letter(image, ink_bounds(image));
    if (!letter) return image;

    Image *normalized = letter_normalize_size(letter);
    free_image(letter);
    free_image(image);

    return normalized;
}


dataset *load_dataset(const char *path) {

    size_t nb_file = 0;
    char **files = malloc(sizeof(char *) * 100000);

    char file[1024];
    for (size_t i = 0; i < 26; i++) {

        char letter = "abcdefghijklmnopqrstuvwxyz"[i];

        char folder[1024];

        snprintf(folder, 1024, "%s/%c", path, letter);

        struct dirent *de;
        DIR *dr = opendir(folder);
        if (!dr) {
            for (size_t k = 0; k < nb_file; k++)
                free(files[k]);
            free(files);
            return NULL;
        }

        while ((de = readdir(dr)) != NULL) {
            if (strcmp(de->d_name, ".") && strcmp(de->d_name, "..")) {
                snprintf(file, 1024, "%c/%s", letter, de->d_name);
                files[nb_file++] = strdup(file);
            }
        }

        closedir(dr);
    }

    qsort(files, nb_file, sizeof(char *), cmp);

    matrix *X = create_matrix(28 * 28, nb_file);
    if (!X) {
        for (size_t k = 0; k < nb_file; k++)
            free(files[k]);
        free(files);
        return NULL;
    }
    matrix *y = create_matrix(26, nb_file);
    if (!y) {
        for (size_t k = 0; k < nb_file; k++)
            free(files[k]);
        free(files);
        free_matrix(X);
        return NULL;
    }

    size_t pos = 0;

    loader *l = start_loader(nb_file);
    if (l)
        display_loader(l);

    #pragma omp parallel for num_threads(NB_USED_THREADS)
    for (size_t i = 0; i < nb_file; i++) {

        char filepath[1024];
        snprintf(filepath, 1024, "%s/%s", path, files[i]);

        char letter = files[i][0];

        Image *image = load_file(filepath);

        for (size_t j = 0; j < 28 * 28; j++)
            *get_matrix_elt(X, j, i) = (float)image->binary_pixels[j].black;

        for (size_t j = 0; j < 26; j++)
            *get_matrix_elt(y, j, i) = (float)(letter - 97 == (int)j);

        free_image(image);

        size_t completed;
        #pragma omp atomic capture
        completed = ++pos;

        if (l && completed % 100 == 0) {
            #pragma omp critical(dataset_loader_progress)
            {
                if (completed > l->step) {
                    update_loader(l, completed);
                    display_loader(l);
                }
            }
        }
    }

    if (l) {
        update_loader(l, nb_file);
        display_loader(l);
        printf("\n");
        free(l);
    }

    dataset *d = malloc(sizeof(dataset));
    if (!d) {
        for (size_t k = 0; k < nb_file; k++)
            free(files[k]);
        free(files);
        free_matrix(X);
        free_matrix(y);
        return NULL;
    }
    d->nb_sample = nb_file;
    d->X = X;
    d->y = y;

    for (size_t k = 0; k < nb_file; k++)
        free(files[k]);
    free(files);

    return d;
}


void free_dataset(dataset *d) {
    if (!d) return;
    free_matrix(d->X);
    free_matrix(d->y);
    free(d);
}


static void swap_rows(matrix *m, size_t a, size_t b) {
    for (size_t x = 0; x < m->width; x++) {
        float t = *get_matrix_elt(m, x, a);
        *get_matrix_elt(m, x, a) = *get_matrix_elt(m, x, b);
        *get_matrix_elt(m, x, b) = t;
    }
}

void shuffle_dataset(dataset *d) {
    for (size_t i = d->nb_sample; i > 1; i--) {
        size_t j = (((size_t)rand() << 15) ^ (size_t)rand()) % i;
        swap_rows(d->X, i - 1, j);
        swap_rows(d->y, i - 1, j);
    }
}


static dataset *slice_dataset(const dataset *d, size_t from, size_t to) {
    size_t n = to - from;

    dataset *s = malloc(sizeof(dataset));
    if (!s) return NULL;

    s->nb_sample = n;
    s->X = create_matrix(d->X->width, n);
    s->y = create_matrix(d->y->width, n);

    if (!s->X || !s->y) {
        if (s->X) free_matrix(s->X);
        if (s->y) free_matrix(s->y);
        free(s);
        return NULL;
    }

    memcpy(s->X->values,
        d->X->values + from * d->X->width,
        n * d->X->width * sizeof(float));
    memcpy(s->y->values,
        d->y->values + from * d->y->width,
        n * d->y->width * sizeof(float));

    return s;
}


int split_dataset(const dataset *d, float ratio,
    dataset **train, dataset **val) {
    size_t n = (size_t)(d->nb_sample * ratio);

    if (n == 0 || n >= d->nb_sample) return 1;

    *train = slice_dataset(d, 0, n);
    *val = slice_dataset(d, n, d->nb_sample);

    if (!*train || !*val) {
        if (*train) free_dataset(*train);
        if (*val) free_dataset(*val);
        return 2;
    }

    return 0;
}
