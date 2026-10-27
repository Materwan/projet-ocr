#include "../include/ai.h"

#include <assert.h>
#include <math.h>

int fn(int A, int B) {
    return (!A && !B) || (A && B);
}

double accuracy(model *m, matrix *y_true) {
    if (!m || !m->layers || !y_true) return -1.0;

    layer *out = m->layers[m->nb_layers - 1];
    if (!out->last_act) return -1.0;

    size_t n = out->last_act->width * out->last_act->height;
    if (y_true->width * y_true->height != n) return -1.0;

    double sum = 0.0;
    for (size_t i = 0; i < n; i++) {
        double a = out->last_act->values[i];
        double y = y_true->values[i];
        
        if (y > 0.5 && a > 0.5) sum += 1.0;
        else if (y <= 0.5 && a <= 0.5) sum += 1.0;
    }

    return sum / (double)n;
}

// Loss du modèle sur (input, y_true), sans modifier les poids
static double loss_at(model *m, matrix *input, matrix *y_true) {
    matrix *res = forward_propagation(m, input);
    double loss = compute_loss(m, y_true);
    free_matrix(res);
    return loss;
}


// Compare le gradient de back_propagation à une différence finie
static void check_gradient(model *m, matrix *input, matrix *y_true) {
    matrix *res = forward_propagation(m, input);
    matrix **dW = NULL;
    matrix **db = NULL;
    int err = back_propagation(m, y_true, &dW, &db);
    free_matrix(res);
    assert(err == 0);

    double h = 1e-6;
    for (size_t l = 0; l < m->nb_layers; l++) {
        matrix *w = m->layers[l]->weights;
        for (size_t y = 0; y < w->height; y++) {
            for (size_t x = 0; x < w->width; x++) {
                double *p = get_matrix_elt(w, x, y);
                double orig = *p;

                *p = orig + h;
                double loss_plus = loss_at(m, input, y_true);
                *p = orig - h;
                double loss_minus = loss_at(m, input, y_true);
                *p = orig;

                double numeric = (loss_plus - loss_minus) / (2 * h);
                double analytic = *get_matrix_elt(dW[l], x, y);
                assert(fabs(numeric - analytic) < 1e-6);
            }
        }
    }

    for (size_t i = 0; i < m->nb_layers; i++) {
        free_matrix(dW[i]);
        free_matrix(db[i]);
    }
    free(dW);
    free(db);
}


int main(void) {

    double lr = 0.1;

    model *m = create_model(2, 4, LOSS_BCE);

    add_layer(m, create_dense_layer(32, RELU));
    add_layer(m, create_dense_layer(1, SIG));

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

    check_gradient(m, input, y_true);

    for (int i = 0; i < 1000; i++) {

        matrix *res = forward_propagation(m, input);

        if (i % 100 == 0)
            printf("Loss : %.4f, Accuracy : %.4f\n", compute_loss(m, y_true), accuracy(m, y_true));

        matrix **dW = NULL;
        matrix **db = NULL;

        back_propagation(m, y_true, &dW, &db);

        update(m, dW, db, lr);

        for (size_t i = 0; i < 2; i++) {
            free_matrix(dW[i]);
            free_matrix(db[i]);
        }
        free(dW);
        free(db);

        free_matrix(res);

    }

    matrix *res = forward_propagation(m, input);
    double final_loss = compute_loss(m, y_true);
    double final_acc = accuracy(m, y_true);
    free_matrix(res);

    printf("Final loss : %.4f, Accuracy : %.4f\n", final_loss, final_acc);
    assert(final_loss < 0.05);
    assert(final_acc == 1.0);

    free_matrix(y_true);
    free_matrix(input);

    destroy_model(m);
}