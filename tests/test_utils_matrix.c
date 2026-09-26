#include "../include/utils_matrix.h"

int test_matrix_mul() {
    float ls1[9] = { 1, 2, 3, 4, 5, 6, 7, 8, 9 };
    float ls2[9] = { 1, 0, 0, 0, 1, 0, 0, 0, 1 };
    float ls3[9] = { 1, 2, 3, 4, 5, 6, 7, 8, 9 };

    matrix *mat1 = create_matrix(3, 3);
    matrix *mat2 = create_matrix(3, 3);
    matrix *mat_res = create_matrix(3, 3);

    for (size_t i = 0; i < 9; i++) {
        mat1->values[i] = ls1[i];
        mat2->values[i] = ls2[i];
        mat_res->values[i] = ls3[i];
    }

    matrix *mat3 = matrix_mul(mat1, mat2);

    int res = matrix_compare(mat3, mat_res);
    if (!res) {
        printf("Expected :\n");
        print_mat(mat_res);
        printf("Got :\n");
        print_mat(mat3);
    } else if (res == -1) {
        printf("Sizes differs :\n");
        printf("Size of first  matrix : %dx%d\n", mat1->width, mat1->height);
        printf("Size of second matrix : %dx%d\n", mat2->width, mat2->height);
    }

    free_matrix(mat1);
    free_matrix(mat2);
    free_matrix(mat3);
    free_matrix(mat_res);

    return res;
}

int test_matrix_add() {
    float ls1[9] = { 1, 2, 3, 4, 5, 6, 7, 8, 9 };
    float ls2[9] = { 1, 0, 0, 0, 1, 0, 0, 0, 1 };
    float ls3[9] = { 2, 2, 3, 4, 6, 6, 7, 8, 10 };

    matrix *mat1 = create_matrix(3, 3);
    matrix *mat2 = create_matrix(3, 3);
    matrix *mat_res = create_matrix(3, 3);

    for (size_t i = 0; i < 9; i++) {
        mat1->values[i] = ls1[i];
        mat2->values[i] = ls2[i];
        mat_res->values[i] = ls3[i];
    }

    matrix *mat3 = matrix_add(mat1, mat2);

    int res = matrix_compare(mat3, mat_res);
    if (!res) {
        printf("Expected :\n");
        print_mat(mat_res);
        printf("Got :\n");
        print_mat(mat3);
    } else if (res == -1) {
        printf("Sizes differs :\n");
        printf("Size of first  matrix : %dx%d\n", mat1->width, mat1->height);
        printf("Size of second matrix : %dx%d\n", mat2->width, mat2->height);
    }

    free_matrix(mat1);
    free_matrix(mat2);
    free_matrix(mat3);
    free_matrix(mat_res);

    return res;
}

int main(void) {
    test_matrix_mul();
}