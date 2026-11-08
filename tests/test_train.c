#include <ai/train.h>

#include "check.h"

static int near(double a, double b) {
    return fabs(a - b) < 1e-9;
}

static matrix *from_values(size_t width, size_t height, const double *v) {
    matrix *m = create_matrix(width, height);
    memcpy(m->values, v, sizeof(double) * width * height);
    return m;
}

// 2 inputs -> 2 RELU units -> 1 linear unit, with hand-picked parameters:
//   layer 0: W = [[1, 2], [3, 4]], b = [1, -1]
//   layer 1: W = [[1], [1]],       b = [0]
static model *known_model(loss_function loss) {
    model *m = create_model(2, 2, loss);
    add_layer(m, create_layer(2, RELU));
    add_layer(m, create_layer(1, NONE));
    init_model(m);

    double w0[] = {1, 2, 3, 4};
    memcpy(m->layers[0]->weights->values, w0, sizeof w0);
    m->layers[0]->bias->values[0] = 1;
    m->layers[0]->bias->values[1] = -1;

    m->layers[1]->weights->values[0] = 1;
    m->layers[1]->weights->values[1] = 1;
    m->layers[1]->bias->values[0] = 0;
    return m;
}

// Samples [1, 1] and [0, -1]: the model above predicts 10 and 0.
static matrix *known_input(void) {
    double x[] = {1, 1, 0, -1};
    return from_values(2, 2, x);
}

static void free_grads(model *m, matrix **dW, matrix **db) {
    for (size_t l = 0; l < m->nb_layers; l++) {
        free_matrix(dW[l]);
        free_matrix(db[l]);
    }
    free(dW);
    free(db);
}

static void test_back_propagation_invalid(void) {
    model *m = known_model(LOSS_MSE);
    matrix *x = known_input();
    double yv[] = {1, 0};
    matrix *y = from_values(1, 2, yv);
    matrix **dW;
    matrix **db;

    CHECK_EQ(back_propagation(NULL, y, &dW, &db), 1);
    CHECK_EQ(back_propagation(m, NULL, &dW, &db), 1);
    CHECK_EQ(back_propagation(m, y, NULL, &db), 1);
    CHECK_EQ(back_propagation(m, y, &dW, NULL), 1);

    free_matrix(forward_propagation(m, x));

    // Expected values with the wrong shape.
    matrix *wrong = create_matrix(2, 2);
    CHECK_EQ(back_propagation(m, wrong, &dW, &db), 1);
    free_matrix(wrong);

    destroy_model(m);

    // BCE needs a sigmoid output layer.
    m = known_model(LOSS_BCE);
    free_matrix(forward_propagation(m, x));
    CHECK_EQ(back_propagation(m, y, &dW, &db), 1);
    destroy_model(m);

    free_matrix(x);
    free_matrix(y);
}

// One linear unit, W = [[1], [2]], b = [0], two samples [3, 4] and [1, 0]:
//   predictions are 11 and 1, expected 10 and 0, so with MSE
//   dZ = 2 * (a - y) = [2, 2] and, averaged over the 2 samples,
//   dW = X^T * dZ / 2 = [4, 4] and db = (2 + 2) / 2 = 2.
static void test_back_propagation_values(void) {
    model *m = create_model(2, 2, LOSS_MSE);
    add_layer(m, create_layer(1, NONE));
    init_model(m);
    m->layers[0]->weights->values[0] = 1;
    m->layers[0]->weights->values[1] = 2;
    m->layers[0]->bias->values[0] = 0;

    double xv[] = {3, 4, 1, 0};
    double yv[] = {10, 0};
    matrix *x = from_values(2, 2, xv);
    matrix *y = from_values(1, 2, yv);
    free_matrix(forward_propagation(m, x));

    matrix **dW;
    matrix **db;
    CHECK_EQ(back_propagation(m, y, &dW, &db), 0);
    CHECK_EQ(dW[0]->width, 1);
    CHECK_EQ(dW[0]->height, 2);
    CHECK_EQ(db[0]->width, 1);
    CHECK_EQ(db[0]->height, 1);
    CHECK(near(dW[0]->values[0], 4.0));
    CHECK(near(dW[0]->values[1], 4.0));
    CHECK(near(db[0]->values[0], 2.0));

    free_grads(m, dW, db);
    free_matrix(x);
    free_matrix(y);
    destroy_model(m);
}

static double loss_of(model *m, matrix *x, matrix *y) {
    free_matrix(forward_propagation(m, x));
    return compute_loss(m, y);
}

// Compare the analytic gradients with central finite differences.
static void check_param(model *m, matrix *x, matrix *y,
                        double *p, double analytic) {
    const double eps = 1e-5;
    double old = *p;

    *p = old + eps;
    double plus = loss_of(m, x, y);
    *p = old - eps;
    double minus = loss_of(m, x, y);
    *p = old;

    CHECK(fabs((plus - minus) / (2.0 * eps) - analytic) < 1e-6);
}

static void test_gradients(loss_function loss) {
    srand(7);
    model *m = create_model(3, 4, loss);
    add_layer(m, create_layer(5, RELU));
    add_layer(m, create_layer(4, RELU));
    add_layer(m, create_layer(1, SIG));
    init_model(m);

    matrix *x = create_matrix(3, 4);
    for (size_t i = 0; i < 12; i++) x->values[i] = get_random(1.0);
    double yv[] = {1, 0, 1, 0};
    matrix *y = from_values(1, 4, yv);

    free_matrix(forward_propagation(m, x));
    matrix **dW;
    matrix **db;
    CHECK_EQ(back_propagation(m, y, &dW, &db), 0);

    for (size_t l = 0; l < m->nb_layers; l++) {
        matrix *w = m->layers[l]->weights;
        matrix *b = m->layers[l]->bias;

        CHECK_EQ(dW[l]->width, w->width);
        CHECK_EQ(dW[l]->height, w->height);
        CHECK_EQ(db[l]->width, b->width);
        CHECK_EQ(db[l]->height, 1);

        for (size_t i = 0; i < w->width * w->height; i++)
            check_param(m, x, y, w->values + i, dW[l]->values[i]);
        for (size_t i = 0; i < b->width; i++)
            check_param(m, x, y, b->values + i, db[l]->values[i]);
    }

    free_grads(m, dW, db);
    free_matrix(x);
    free_matrix(y);
    destroy_model(m);
}

// XNOR on 2 inputs, the same problem as ai_example.
static model *xnor_model(activation_function out, matrix **x, matrix **y) {
    srand(42);
    model *m = create_model(2, 4, LOSS_BCE);
    add_layer(m, create_layer(16, RELU));
    add_layer(m, create_layer(1, out));
    init_model(m);

    double xv[] = {0, 0, 0, 1, 1, 0, 1, 1};
    double yv[] = {1, 0, 0, 1};
    *x = from_values(2, 4, xv);
    *y = from_values(1, 4, yv);
    return m;
}

static void test_train_invalid(void) {
    matrix *x;
    matrix *y;
    model *m = xnor_model(SIG, &x, &y);

    CHECK_EQ(train(NULL, x, y, 1, 0.1, NULL, NULL), 1);
    CHECK_EQ(train(m, NULL, y, 1, 0.1, NULL, NULL), 1);
    CHECK_EQ(train(m, x, NULL, 1, 0.1, NULL, NULL), 1);
    CHECK_EQ(train(m, x, y, 0, 0.1, NULL, NULL), 1);
    CHECK_EQ(train(m, x, y, 1, 0.0, NULL, NULL), 1);
    CHECK_EQ(train(m, x, y, 1, -1.0, NULL, NULL), 1);

    // Inputs with the wrong shape: forward propagation fails.
    matrix *bad = create_matrix(3, 4);
    CHECK_EQ(train(m, bad, y, 1, 0.1, NULL, NULL), 2);
    free_matrix(bad);

    destroy_model(m);
    free_matrix(x);
    free_matrix(y);

    // BCE with a non sigmoid output: back propagation fails.
    m = xnor_model(NONE, &x, &y);
    CHECK_EQ(train(m, x, y, 1, 0.1, NULL, NULL), 3);
    destroy_model(m);
    free_matrix(x);
    free_matrix(y);
}

static void test_train(void) {
    matrix *x;
    matrix *y;
    model *m = xnor_model(SIG, &x, &y);
    const size_t epochs = 100;
    double *losses = NULL;
    double *accuracies = NULL;

    CHECK_EQ(train(m, x, y, epochs, 1.0, &losses, &accuracies), 0);
    CHECK(losses != NULL);
    CHECK(accuracies != NULL);

    // The first entry is the loss before any update, the model must learn.
    CHECK(losses[epochs - 1] < losses[0]);
    CHECK(losses[epochs - 1] < 0.69);
    for (size_t i = 0; i < epochs; i++) {
        CHECK(losses[i] >= 0.0);
        CHECK(accuracies[i] >= 0.0 && accuracies[i] <= 1.0);
    }

    // Histories are optional.
    CHECK_EQ(train(m, x, y, 1, 1.0, NULL, NULL), 0);

    free(losses);
    free(accuracies);
    free_matrix(x);
    free_matrix(y);
    destroy_model(m);
}

// With a tiny learning rate the model does not move: the histories can be
// compared with hand-computed values. The model predicts [10, 0].
static void test_train_history(void) {
    matrix *x = known_input();
    double *losses = NULL;
    double *accuracies = NULL;

    // Both samples right: MSE = ((10 - 1)^2 + 0) / 2, accuracy 2 / 2.
    double good[] = {1, 0};
    matrix *y = from_values(1, 2, good);
    model *m = known_model(LOSS_MSE);
    CHECK_EQ(train(m, x, y, 2, 1e-12, &losses, &accuracies), 0);
    for (size_t i = 0; i < 2; i++) {
        CHECK(fabs(losses[i] - 40.5) < 1e-6);
        CHECK(near(accuracies[i], 1.0));
    }
    free(losses);
    free(accuracies);
    free_matrix(y);
    destroy_model(m);

    // Both samples wrong: MSE = (10^2 + 1^2) / 2, accuracy 0 / 2.
    double bad[] = {0, 1};
    y = from_values(1, 2, bad);
    m = known_model(LOSS_MSE);
    CHECK_EQ(train(m, x, y, 1, 1e-12, &losses, &accuracies), 0);
    CHECK(near(losses[0], 50.5));
    CHECK(near(accuracies[0], 0.0));
    free(losses);
    free(accuracies);
    free_matrix(y);
    destroy_model(m);

    free_matrix(x);
}

int main(void) {
    printf("Running train tests...\n");

    test_back_propagation_invalid();
    test_back_propagation_values();
    test_gradients(LOSS_BCE);
    test_gradients(LOSS_MSE);
    test_train_invalid();
    test_train();
    test_train_history();

    printf(check_failures ? "train tests FAILED\n"
                          : "All train tests passed\n");
    return CHECK_SUMMARY();
}
