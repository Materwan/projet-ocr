#include "../include/ai.h"

int fn(int A, int B) {
    return (!A && !B) || (A && B);
}

double mean_square_error(matrix *y_pred, matrix *y_true) {
    matrix *neg = matrix_mul_scal(y_true, -1.0);
    matrix *tmp = matrix_add(y_pred, neg);

    double res = 0.0;
    for (size_t i = 0; i < y_pred->width * y_pred->height; i++) {
        res += tmp->values[i] * tmp->values[i];
    }

    free_matrix(neg);
    free_matrix(tmp);

    return res / (y_pred->width * y_pred->height);
}

int main(void) {

    double lr = 0.001;

    model *m = create_model(2, 4);

    add_layer(m, create_dense_layer(32));
    add_layer(m, create_dense_layer(1));

    init_model(m);

    summary(m);

    matrix *input = create_matrix(2, 4);
    *get_matrix_elt(input, 0, 0) = 0;
    *get_matrix_elt(input, 1, 0) = 0;
    *get_matrix_elt(input, 0, 1) = 0;
    *get_matrix_elt(input, 1, 1) = 1;
    *get_matrix_elt(input, 0, 2) = 1;
    *get_matrix_elt(input, 1, 2) = 0;
    *get_matrix_elt(input, 0, 3) = 1;
    *get_matrix_elt(input, 1, 3) = 1;

    matrix *y_true = create_matrix(1, 4);
    *get_matrix_elt(y_true, 0, 0) = fn(0, 0);
    *get_matrix_elt(y_true, 0, 1) = fn(0, 1);
    *get_matrix_elt(y_true, 0, 2) = fn(1, 0);
    *get_matrix_elt(y_true, 0, 3) = fn(1, 1);

    print_matrix(input);

    for (int i = 0; i < 100; i++) {

        matrix *res = forward_propagation(m, input);

        printf("Loss : %.2f\n", mean_square_error(res, y_true));

        matrix **dW = NULL;
        matrix **db = NULL;

        back_propagation(m, y_true, &dW, &db);

        matrix *tmp;
        matrix *neg;
        for (size_t l = 0; l < 2; l++) {
            tmp = m->layers[l]->weights;
            neg = matrix_mul_scal(dW[l], -1.0 * lr);
            m->layers[l]->weights = matrix_add(tmp, neg);

            free_matrix(tmp);
            free_matrix(neg);

            tmp = m->layers[l]->bias;
            neg = matrix_mul_scal(db[l], -1.0 * lr);
            m->layers[l]->bias = matrix_add(tmp, neg);

            free_matrix(tmp);
            free_matrix(neg);
        }

        for (size_t i = 0; i < 2; i++) {
            free_matrix(dW[i]);
            free_matrix(db[i]);
        }
        free(dW);
        free(db);

        free_matrix(res);

    }

    free_matrix(y_true);
    free_matrix(input);

    destroy_model(m);
}