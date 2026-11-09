#include <ai/dataset.h>

#include <dirent.h>
#include <string.h>


static int cmp(const void *a, const void *b) {
    return strcmp(*(char *const *)a, *(char *const *)b);
}


static Image *load_file(const char *path) {

    Image *image = load_image(path);
    image_to_gray(image);
    gray_image_to_binary(image);

    return image;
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

    #pragma omp parallel for num_threads(NB_USED_THREADS)
    for (size_t i = 0; i < nb_file; i++) {

        if ((pos + 1) % 1000 == 0) {
            printf("\r%.5ld/%ld", pos + 1, nb_file);
            fflush(stdout);
        }

        char filepath[1024];
        snprintf(filepath, 1024, "%s/%s", path, files[i]);

        char letter = files[i][0];

        Image *image = load_file(filepath);

        for (size_t j = 0; j < 28 * 28; j++)
            *get_matrix_elt(X, j, i) = (double)image->binary_pixels[j].black;

        for (size_t j = 0; j < 26; j++)
            *get_matrix_elt(y, j, i) = (double)(letter - 97 == (int)j);

        free_image(image);

        pos++;
    }

    printf("\r%.5ld/%ld", nb_file, nb_file);
    fflush(stdout);
    printf("\n");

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
