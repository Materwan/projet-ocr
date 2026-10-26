#include "../include/utils_matrix.h"

int test_matrix_mul() {
    printf("Test matrix mul :\n");

    matrix *mat1 = arange_matrix(3, 3);
    matrix *mat2 = identity_matrix(3);
    matrix *mat_res = arange_matrix(3, 3);

    matrix *mat3 = matrix_mul(mat1, mat2);

    int res = matrix_compare(mat3, mat_res);
    if (res == 1) {
        printf("Expected :\n");
        print_matrix(mat_res);
        printf("Got :\n");
        print_matrix(mat3);
    } else if (res == -1) {
        printf("Sizes differs :\n");
        printf("Size of first  matrix : %ldx%ld\n", mat1->width, mat1->height);
        printf("Size of second matrix : %ldx%ld\n", mat2->width, mat2->height);
    } else if (res == -2) {
        printf("Error\n");
    } {
        printf("Test passed\n");
    }

    free_matrix(mat1);
    free_matrix(mat2);
    free_matrix(mat3);
    free_matrix(mat_res);

    printf("\n");

    return res;
}

int test_matrix_mul_scal() {
    printf("Test matrix scalar mul :\n");

    matrix *mat = arange_matrix(3, 2);
    matrix *expected = create_matrix(3, 2);
    for (size_t i = 0; i < 6; i++) {
        expected->values[i] = mat->values[i] * 2.0;
    }

    matrix *result = matrix_mul_scal(mat, 2.0);
    int res = matrix_compare(result, expected);
    if (res == 0) printf("Test passed\n");
    else printf("Test failed\n");

    free_matrix(mat);
    free_matrix(expected);
    free_matrix(result);

    printf("\n");
    return res;
}

int test_matrix_add() {
    printf("Test matrix add :\n");
    float ls[9] = { 2, 2, 3, 4, 6, 6, 7, 8, 10 };

    matrix *mat1 = arange_matrix(3, 3);
    matrix *mat2 = identity_matrix(3);
    matrix *mat_res = arange_matrix(3, 3);

    for (size_t i = 0; i < 9; i++) {
        mat_res->values[i] = ls[i];
    }

    matrix *mat3 = matrix_add(mat1, mat2);

    int res = matrix_compare(mat3, mat_res);
    if (res == 1) {
        printf("Expected :\n");
        print_matrix(mat_res);
        printf("Got :\n");
        print_matrix(mat3);
    } else if (res == -1) {
        printf("Sizes differs :\n");
        printf("Size of first  matrix : %ldx%ld\n", mat1->width, mat1->height);
        printf("Size of second matrix : %ldx%ld\n", mat2->width, mat2->height);
    } else if (res == -2) {
        printf("Error\n");
    } else {
        printf("Test passed\n");
    }

    free_matrix(mat1);
    free_matrix(mat2);
    free_matrix(mat3);
    free_matrix(mat_res);

    printf("\n");

    return res;
}

int main(void) {

    test_matrix_add();
    test_matrix_mul();
    test_matrix_mul_scal();

    matrix *m = arange_matrix(5, 5);
    print_matrix(m);
    free_matrix(m);

    return 0;
}