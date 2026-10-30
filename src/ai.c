#include "../include/ai.h"


int main(void) {
    model *m = create_model(2, 4, LOSS_BCE);
    layer *l1 = create_dense_layer(16, RELU);
    layer *l2 = create_dense_layer(1, SIG);

    size_t epoch = 30;
    double lr = 1;

    add_layer(m, l1);
    add_layer(m, l2);
    init_model(m);

    matrix *X = create_matrix(2, 4);
    *get_matrix_elt(X, 0, 0) = 0;
    *get_matrix_elt(X, 1, 0) = 0;
    *get_matrix_elt(X, 0, 1) = 0;
    *get_matrix_elt(X, 1, 1) = 1;
    *get_matrix_elt(X, 0, 2) = 1;
    *get_matrix_elt(X, 1, 2) = 0;
    *get_matrix_elt(X, 0, 3) = 1;
    *get_matrix_elt(X, 1, 3) = 1;

    matrix *y_true = create_matrix(1, 4);
    *get_matrix_elt(y_true, 0, 0) = 1;
    *get_matrix_elt(y_true, 0, 1) = 0;
    *get_matrix_elt(y_true, 0, 2) = 0;
    *get_matrix_elt(y_true, 0, 3) = 1;

    double *losses;
    double *accuracies;

    train(m, X, y_true, epoch, lr, &losses, &accuracies);

    destroy_model(m);
    free_matrix(X);
    free_matrix(y_true);
    free(losses);
    free(accuracies);

    return 0;
}