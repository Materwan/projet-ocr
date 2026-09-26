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


matrix *matrix_mul(matrix *matrix1, matrix *matrix2) {
    if (matrix1->width != matrix2->height) {
        return NULL;
    }

    matrix *res = create_matrix(matrix2->width, matrix1->height);
    if (!res) return NULL;

    unsigned int i, j, k;

    for (i = 0; i < res->height; i++) {  // Line result
        for (j = 0; j < res->width; j++) {  // Column result
            float tmp_res = 0;
            for (k = 0; k < matrix1->width; k++) {  // Sum for this place
                // matrix1[i][k] * matrix2[k][j]
                tmp_res += matrix1->values[i * matrix1->width + k] * matrix2->values[k * matrix2->width + j];
            }
            res->values[i * res->width + j] = tmp_res;  // Store result
        }
    }

    return res;
}


void print_mat(matrix *matrix) {
    unsigned int i, j;
    for (i = 0; i < matrix->width; i++) {
        for (j = 0; j < matrix->height; j++) {
            printf("%f ", matrix->values[i * matrix->width + j]);
        }
        printf("\n");
    }
    printf("\n");
}
