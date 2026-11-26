#include <common/matrix.h>


matrix *create_matrix(size_t width, size_t height) {
    matrix *res = malloc(sizeof(matrix));
    if (!res) return NULL;

    res->values = malloc(sizeof(float) * width * height);
    if (!res->values) { free(res); return NULL; }

    res->width = width;
    res->height = height;

    return res;
}


void free_matrix(matrix *m) {
    free(m->values);
    free(m);
}


float *get_matrix_elt(matrix *matrix, size_t x, size_t y) {
    return matrix->values + y * matrix->width + x;
}


void print_matrix(matrix *m) {
    if (!m) { printf("NULL\n"); return; };
    char buf[64];

    char dots[PRINT_DIGIT + 1];
    for (size_t i = 0; i <= PRINT_DIGIT; i++)
        dots[i] = '.';
    dots[PRINT_DIGIT] = '\0';

    printf("Shape : (%lu, %lu)\n", (unsigned long)m->width,
        (unsigned long)m->height);
    for (size_t y = 0; y < m->height; y++) {
        if (y == MAX_PRINT_ROWS / 2 && m->height > MAX_PRINT_ROWS) {

            for (size_t x = 0; x < m->width; x++) {
                // printf("(%ld, %ld)", x, y);

                if (x == MAX_PRINT_COLS / 2 && m->width > MAX_PRINT_COLS) {
                    printf("%s ", dots);
                    x = m->width - 6;
                }

                else printf("%s ", dots);
            }
            y = m->height - (MAX_PRINT_ROWS / 2 + 1);
        } else {

            for (size_t x = 0; x < m->width; x++) {
                // printf("(%ld, %ld)", x, y);

                if (x == MAX_PRINT_COLS / 2 && m->width > MAX_PRINT_COLS) {
                        printf("%s ", dots);
                        x = m->width - (MAX_PRINT_COLS / 2 + 1);
                    }

                else {
                    snprintf(buf, sizeof(buf), "%f ", *get_matrix_elt(m, x, y));
                    buf[PRINT_DIGIT] = '\0';
                    printf("%s ", buf);
                }
            }
        }
        printf("\n");
    }
    printf("\n");
}


matrix *matrix_add(matrix *m1, matrix *m2) {
    if (!m1 || !m2) return NULL;
    if (m1->width != m2->width || m1->height != m2->height) return NULL;

    matrix *res = create_matrix(m1->width, m1->height);
    if (!res) return NULL;

    for (size_t y = 0; y < res->height; y++) {
        for (size_t x = 0; x < res->width; x++) {
            *get_matrix_elt(res, x, y) = *get_matrix_elt(m1, x, y)
            + *get_matrix_elt(m2, x, y);
        }
    }

    return res;
}


matrix *matrix_mul(matrix *m1, matrix *m2) {
    if (!m1 || !m2) return NULL;
    if (m1->width != m2->height) return NULL;

    matrix *res = create_matrix(m2->width, m1->height);
    if (!res) return NULL;

    #pragma omp parallel for num_threads(USED_THREADS_MATMUL)
    for (size_t y = 0; y < res->height; y++) {
        float *out = res->values + y * res->width;
        const float *a = m1->values + y * m1->width;

        for (size_t x = 0; x < res->width; x++) out[x] = 0;

        for (size_t k = 0; k < m1->width; k++) {
            const float ak = a[k];
            const float *b = m2->values + k * m2->width;
            for (size_t x = 0; x < res->width; x++)
                out[x] += ak * b[x];
        }
    }

    return res;
}


matrix *matrix_mul_scal(matrix *m1, float scalar) {
    if (!m1) return NULL;

    matrix *res = create_matrix(m1->width, m1->height);
    if (!res) return NULL;

    for (size_t y = 0; y < res->height; y++) {
        for (size_t x = 0; x < res->width; x++) {
            *get_matrix_elt(res, x, y) = *get_matrix_elt(m1, x, y) * scalar;
        }
    }

    return res;
}


int matrix_compare(matrix *m1, matrix *m2) {
    if (!m1 || !m2) return -1;
    if (m1->width != m2->width || m1->height != m2->height) return 2;

    for (size_t y = 0; y < m1->height; y++) {
        for (size_t x = 0; x < m1->width; x++) {
            if (*get_matrix_elt(m1, x, y) != *get_matrix_elt(m2, x, y)) {
                return 1;
            }
        }
    }
    return 0;
}


matrix *matrix_fill(size_t width, size_t height, float value) {
    matrix *res = create_matrix(width, height);

    for (size_t y = 0; y < res->height; y++) {
        for (size_t x = 0; x < res->width; x++) {
            *get_matrix_elt(res, x, y) = value;
        }
    }

    return res;
}


matrix *identity_matrix(size_t size) {
    matrix *res = create_matrix(size, size);

    for (size_t y = 0; y < res->height; y++) {
        for (size_t x = 0; x < res->width; x++) {
            if (x == y)
                *get_matrix_elt(res, x, y) = 1.0;
            else
                *get_matrix_elt(res, x, y) = 0.0;
        }
    }

    return res;
}


matrix *arange_matrix(size_t width, size_t height) {
    matrix *res = create_matrix(width, height);

    float value = 1.0;
    for (size_t y = 0; y < res->height; y++) {
        for (size_t x = 0; x < res->width; x++) {
            *get_matrix_elt(res, x, y) = value;
            value += 1.0;
        }
    }

    return res;
}


void matrix_map(matrix *m, matrix_mapping_function func) {
    for (size_t y = 0; y < m->height; y++) {
        for (size_t x = 0; x < m->width; x++) {
            *get_matrix_elt(m, x, y) = func(*get_matrix_elt(m, x, y));
        }
    }
}


void matrix_ReLu_initialize(matrix *m, unsigned int n_in) {
    for (size_t y = 0; y < m->height; y++) {
        for (size_t x = 0; x < m->width; x++) {
            *get_matrix_elt(m, x, y) = random_weight_ReLu(n_in);
        }
    }
}


void matrix_sig_initialize(matrix *m, unsigned int n_in) {
    for (size_t y = 0; y < m->height; y++) {
        for (size_t x = 0; x < m->width; x++) {
            *get_matrix_elt(m, x, y) = random_weight_sig(n_in);
        }
    }
}


matrix *copy_matrix(matrix *m) {
    matrix *res = create_matrix(m->width, m->height);

    for (size_t y = 0; y < m->height; y++) {
        for (size_t x = 0; x < m->width; x++) {
            *get_matrix_elt(res, x, y) = *get_matrix_elt(m, x, y);
        }
    }

    return res;
}


matrix *transpose(matrix *m) {
    matrix *res = create_matrix(m->height, m->width);

    for (size_t y = 0; y < m->height; y++) {
        for (size_t x = 0; x < m->width; x++) {
            *get_matrix_elt(res, y, x) = *get_matrix_elt(m, x, y);
        }
    }

    return res;
}