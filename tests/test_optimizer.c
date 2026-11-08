#include <ai/optimizer.h>
#include <ai/model.h>

#include "check.h"

static int near(double a, double b) {
    return fabs(a - b) < 1e-9;
}

static matrix *from_values(size_t width, size_t height, const double *v) {
    matrix *m = create_matrix(width, height);
    memcpy(m->values, v, sizeof(double) * width * height);
    return m;
}

static void test_update_invalid(void) {
    model *m = create_model(2, 1, LOSS_MSE);
    add_layer(m, create_layer(2, NONE));
    init_model(m);

    double w[] = {1, 2, 3, 4};
    memcpy(m->layers[0]->weights->values, w, sizeof w);

    double gw[] = {1, 2, 3, 4};
    double gb[] = {10, 20};
    matrix *dW[] = {from_values(2, 2, gw)};
    matrix *db[] = {from_values(2, 1, gb)};

    CHECK_EQ(update(NULL, dW, db, 0.1), 1);
    CHECK_EQ(update(m, NULL, db, 0.1), 1);
    CHECK_EQ(update(m, dW, NULL, 0.1), 1);
    CHECK_EQ(update(m, dW, db, 0.0), 1);
    CHECK_EQ(update(m, dW, db, -0.1), 1);

    matrix *missing[] = {NULL};
    CHECK_EQ(update(m, missing, db, 0.1), 1);
    CHECK_EQ(update(m, dW, missing, 0.1), 1);

    // Nothing changed.
    for (size_t i = 0; i < 4; i++)
        CHECK(near(m->layers[0]->weights->values[i], w[i]));

    free_matrix(dW[0]);
    free_matrix(db[0]);
    destroy_model(m);
}

static void test_update(void) {
    model *m = create_model(2, 1, LOSS_MSE);
    add_layer(m, create_layer(2, NONE));
    init_model(m);

    double w[] = {1, 2, 3, 4};
    memcpy(m->layers[0]->weights->values, w, sizeof w);
    m->layers[0]->bias->values[0] = 1;
    m->layers[0]->bias->values[1] = 1;

    double gw[] = {1, 2, 3, 4};
    double gb[] = {10, 20};
    matrix *dW[] = {from_values(2, 2, gw)};
    matrix *db[] = {from_values(2, 1, gb)};

    // param -= lr * grad
    CHECK_EQ(update(m, dW, db, 0.1), 0);
    double expected_w[] = {0.9, 1.8, 2.7, 3.6};
    for (size_t i = 0; i < 4; i++)
        CHECK(near(m->layers[0]->weights->values[i], expected_w[i]));
    CHECK(near(m->layers[0]->bias->values[0], 0.0));
    CHECK(near(m->layers[0]->bias->values[1], -1.0));

    // The gradients are only read.
    for (size_t i = 0; i < 4; i++)
        CHECK(near(dW[0]->values[i], gw[i]));
    CHECK(near(db[0]->values[1], 20.0));

    free_matrix(dW[0]);
    free_matrix(db[0]);
    destroy_model(m);
}

static void test_update_zero_gradient(void) {
    model *m = create_model(2, 1, LOSS_MSE);
    add_layer(m, create_layer(2, NONE));
    init_model(m);

    double w[] = {1, 2, 3, 4};
    memcpy(m->layers[0]->weights->values, w, sizeof w);
    m->layers[0]->bias->values[0] = 5;
    m->layers[0]->bias->values[1] = 6;

    matrix *dW[] = {matrix_fill(2, 2, 0.0)};
    matrix *db[] = {matrix_fill(2, 1, 0.0)};

    CHECK_EQ(update(m, dW, db, 0.5), 0);
    for (size_t i = 0; i < 4; i++)
        CHECK(near(m->layers[0]->weights->values[i], w[i]));
    CHECK(near(m->layers[0]->bias->values[0], 5.0));
    CHECK(near(m->layers[0]->bias->values[1], 6.0));

    free_matrix(dW[0]);
    free_matrix(db[0]);
    destroy_model(m);
}

// Every layer is updated with its own gradient.
static void test_update_layers(void) {
    model *m = create_model(2, 1, LOSS_MSE);
    add_layer(m, create_layer(2, NONE));
    add_layer(m, create_layer(1, NONE));
    init_model(m);

    double zeros[] = {0, 0, 0, 0};
    memcpy(m->layers[0]->weights->values, zeros, sizeof(double) * 4);
    memcpy(m->layers[0]->bias->values, zeros, sizeof(double) * 2);
    memcpy(m->layers[1]->weights->values, zeros, sizeof(double) * 2);
    m->layers[1]->bias->values[0] = 0;

    double gw0[] = {1, 2, 3, 4};
    double gb0[] = {1, 1};
    double gw1[] = {10, 20};
    double gb1[] = {5};
    matrix *dW[] = {from_values(2, 2, gw0), from_values(1, 2, gw1)};
    matrix *db[] = {from_values(2, 1, gb0), from_values(1, 1, gb1)};

    CHECK_EQ(update(m, dW, db, 0.5), 0);

    double expected_w0[] = {-0.5, -1.0, -1.5, -2.0};
    for (size_t i = 0; i < 4; i++)
        CHECK(near(m->layers[0]->weights->values[i], expected_w0[i]));
    CHECK(near(m->layers[0]->bias->values[0], -0.5));
    CHECK(near(m->layers[0]->bias->values[1], -0.5));
    CHECK(near(m->layers[1]->weights->values[0], -5.0));
    CHECK(near(m->layers[1]->weights->values[1], -10.0));
    CHECK(near(m->layers[1]->bias->values[0], -2.5));

    for (size_t i = 0; i < 2; i++) {
        free_matrix(dW[i]);
        free_matrix(db[i]);
    }
    destroy_model(m);
}

int main(void) {
    printf("Running optimizer tests...\n");

    test_update_invalid();
    test_update();
    test_update_zero_gradient();
    test_update_layers();

    printf(check_failures ? "optimizer tests FAILED\n"
                          : "All optimizer tests passed\n");
    return CHECK_SUMMARY();
}
