#include "../include/utils_matrix.h"


matrix *create_matrix(unsigned int width, unsigned int height) {
    matrix *res = malloc(sizeof(matrix));
    if (!res) return NULL;
    res->values = malloc(sizeof(float) * width * height);
    res->width=width;
    res->height=height;
    return res;
}


void free_matrix(matrix *matrix) {
    free(matrix->values);
    free(matrix);
}


float *get_elt(matrix *matrix, int x, int y) {
    return matrix->values + (y * matrix->width) + x;
}


matrix *matrix_mul(matrix *matrix1, matrix *matrix2) {
    if (!matrix1 || !matrix2) return NULL;
    if (matrix1->width != matrix2->height) return NULL;

    matrix *res = create_matrix(matrix2->width, matrix1->height);
    if (!res) return NULL;

    unsigned int i, j, k;

    for (i = 0; i < res->height; i++) {  // Line result
        for (j = 0; j < res->width; j++) {  // Column result
            float tmp_res = 0;
            for (k = 0; k < matrix1->width; k++) {  // Sum for this place
                // matrix1[i][k] * matrix2[k][j]
                tmp_res += *get_elt(matrix1, k, i) * *get_elt(matrix2, j, k);
            }
            *get_elt(res, j, i) = tmp_res;
        }
    }

    return res;
}


matrix *matrix_add(matrix *matrix1, matrix *matrix2) {
    if (!matrix1 || !matrix2) return NULL;
    if (matrix1->width != matrix2->width
        || matrix1->height != matrix2->height) return NULL;

    matrix *res = create_matrix(matrix1->width, matrix1->height);
    if (!res) return NULL;

    for (size_t i = 0; i < res->width; i++) {
        for (size_t j = 0; j < res->height; j++) {
            *get_elt(res, i, j) = *get_elt(matrix1, i, j)
                                + *get_elt(matrix2, i, j);
        }
    }

    return res;
}


void print_mat(matrix *matrix) {
    unsigned int i, j;
    for (i = 0; i < matrix->width; i++) {
        for (j = 0; j < matrix->height; j++) {
            printf("%.2f ", matrix->values[i * matrix->width + j]);
            if (j == 4 && matrix->height > 10) {
                j = matrix->height - 6;
                printf(". . .");
            }
        }
        printf("\n");
        if (i == 4 && matrix->width > 10) {
            i = matrix->width - 6;
            printf(".\n.\n.\n");
        }
    }
    printf("\n");
}


int matrix_compare(matrix *matrix1, matrix *matrix2) {
    if (!matrix1 || !matrix2) return -1;
    if (matrix1->width != matrix2->width
        || matrix1->height != matrix2->height) return 0;
    
    for (size_t i = 0; i < matrix1->width; i++) {
        for (size_t j = 0; j < matrix1->height; j++) {
            if (*get_elt(matrix1, i, j) != *get_elt(matrix2, i, j)) return 0;
        }
    }

    return 1;
}
