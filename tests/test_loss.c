#include <ai/model.h>

#include "check.h"

static int near(float a, float b) {
    return fabs(a - b) < 1e-6;
}

static float sig(float x) {
    return 1.0 / (1.0 + exp(-x));
}

static matrix *column(const float *v, size_t n) {
    matrix *m = create_matrix(1, n);
    memcpy(m->values, v, sizeof(float) * n);
    return m;
}

// One output unit, n samples. Fakes a forward pass by writing the layer
// caches directly (z may be NULL when the loss does not need it).
static model *fake_model(loss_function loss, activation_function act,
                         const float *a, const float *z, size_t n) {
    model *m = create_model(1, n, loss);
    add_layer(m, create_layer(1, act));
    m->layers[0]->last_act = column(a, n);
    if (z) m->layers[0]->last_z = column(z, n);
    return m;
}

// n samples, k classes: the output of a softmax layer (one sample per line),
// forward pass faked. The matrix is a copy of v, k wide and n high.
static matrix *rows(const float *v, size_t k, size_t n) {
    matrix *m = create_matrix(k, n);
    memcpy(m->values, v, sizeof(float) * k * n);
    return m;
}

static model *fake_softmax(const float *a, size_t k, size_t n) {
    model *m = create_model(1, n, LOSS_CCE);
    add_layer(m, create_layer(k, SOFTMAX));
    m->layers[0]->last_act = rows(a, k, n);
    return m;
}

static void test_compute_loss_invalid(void) {
    float a[] = {0.5};
    float yv[] = {1.0};
    matrix *y = column(yv, 1);
    model *m = fake_model(LOSS_MSE, SIG, a, NULL, 1);

    CHECK(compute_loss(NULL, y) < 0);
    CHECK(compute_loss(m, NULL) < 0);

    // Expected values with another size than the prediction.
    float yv2[] = {1.0, 0.0};
    matrix *y2 = column(yv2, 2);
    CHECK(compute_loss(m, y2) < 0);
    free_matrix(y2);

    // No forward pass done yet.
    free_matrix(m->layers[0]->last_act);
    m->layers[0]->last_act = NULL;
    CHECK(compute_loss(m, y) < 0);

    // No layers at all.
    model *empty = create_model(1, 1, LOSS_MSE);
    CHECK(compute_loss(empty, y) < 0);

    destroy_model(empty);
    destroy_model(m);
    free_matrix(y);
}

static void test_compute_loss_mse(void) {
    float a[] = {0.5, 1.0, 0.2};
    float yv[] = {0.0, 1.0, 1.0};
    matrix *y = column(yv, 3);
    model *m = fake_model(LOSS_MSE, SIG, a, NULL, 3);

    CHECK(near(compute_loss(m, y), (0.25 + 0.0 + 0.64) / 3.0));

    free_matrix(m->layers[0]->last_act);
    m->layers[0]->last_act = column(yv, 3);
    CHECK(near(compute_loss(m, y), 0.0));

    destroy_model(m);
    free_matrix(y);
}

static void test_compute_loss_bce(void) {
    float yv[] = {1.0, 0.0};
    matrix *y = column(yv, 2);

    float a[] = {0.9, 0.1};
    model *m = fake_model(LOSS_BCE, SIG, a, NULL, 2);
    CHECK(near(compute_loss(m, y), -log(0.9)));
    destroy_model(m);

    float half[] = {0.5, 0.5};
    m = fake_model(LOSS_BCE, SIG, half, NULL, 2);
    CHECK(near(compute_loss(m, y), log(2.0)));
    destroy_model(m);

    // Saturated predictions are clamped: the loss stays finite.
    // 1 - LOSS_EPS is not exact in a float (1 - p loses ~4 digits), so
    // the comparison with -log(LOSS_EPS) needs a looser tolerance.
    float wrong[] = {0.0, 1.0};
    m = fake_model(LOSS_BCE, SIG, wrong, NULL, 2);
    float loss = compute_loss(m, y);
    CHECK(isfinite(loss));
    CHECK(fabs(loss + log(LOSS_EPS)) < 1e-3);
    destroy_model(m);

    float exact[] = {1.0, 0.0};
    m = fake_model(LOSS_BCE, SIG, exact, NULL, 2);
    CHECK(compute_loss(m, y) < 1e-9);
    destroy_model(m);

    free_matrix(y);
}

// 2 samples of 3 classes, the true classes are 0 and 1.
static void test_compute_loss_cce(void) {
    float yv[] = {1, 0, 0, 0, 1, 0};
    matrix *y = rows(yv, 3, 2);

    // Only the true class counts: mean of -ln(p_true) over the samples.
    float a[] = {0.7, 0.2, 0.1, 0.1, 0.8, 0.1};
    model *m = fake_softmax(a, 3, 2);
    CHECK(near(compute_loss(m, y), (-log(0.7) - log(0.8)) / 2.0));
    destroy_model(m);

    // A model that hesitates equally between the classes: ln(3).
    float uniform[] = {1.0 / 3, 1.0 / 3, 1.0 / 3, 1.0 / 3, 1.0 / 3, 1.0 / 3};
    m = fake_softmax(uniform, 3, 2);
    CHECK(near(compute_loss(m, y), log(3.0)));
    destroy_model(m);

    // Certain and right: no loss.
    m = fake_softmax(yv, 3, 2);
    CHECK(compute_loss(m, y) < 1e-9);
    destroy_model(m);

    // Probability 0 on the true class is clamped: the loss stays finite.
    float wrong[] = {0, 1, 0, 0, 1, 0};
    m = fake_softmax(wrong, 3, 2);
    float loss = compute_loss(m, y);
    CHECK(isfinite(loss));
    CHECK(fabs(loss + log(LOSS_EPS) / 2.0) < 1e-3);
    destroy_model(m);

    // Expected values with the wrong size.
    m = fake_softmax(a, 3, 2);
    matrix *y1 = rows(yv, 3, 1);
    CHECK(compute_loss(m, y1) < 0);
    free_matrix(y1);
    destroy_model(m);

    free_matrix(y);
}

static void test_loss_derivative_cce(void) {
    float a[] = {0.7, 0.2, 0.1, 0.1, 0.8, 0.1};
    float yv[] = {1, 0, 0, 0, 1, 0};
    matrix *y = rows(yv, 3, 2);
    matrix *dz = create_matrix(3, 2);
    model *m = fake_softmax(a, 3, 2);

    // The softmax Jacobian cancels out: dZ = a - y.
    loss_derivative(m, y, dz);
    for (size_t i = 0; i < 6; i++)
        CHECK(near(dz->values[i], a[i] - yv[i]));

    destroy_model(m);
    free_matrix(dz);
    free_matrix(y);
}

static void test_loss_derivative_bce(void) {
    float a[] = {0.9, 0.3, 0.5};
    float yv[] = {1.0, 0.0, 1.0};
    matrix *y = column(yv, 3);
    matrix *dz = create_matrix(1, 3);
    model *m = fake_model(LOSS_BCE, SIG, a, NULL, 3);

    // sigma' cancels out: dZ = a - y (z is not even needed).
    loss_derivative(m, y, dz);
    for (size_t i = 0; i < 3; i++)
        CHECK(near(dz->values[i], a[i] - yv[i]));

    destroy_model(m);
    free_matrix(dz);
    free_matrix(y);
}

static void test_loss_derivative_mse(void) {
    float yv[] = {1.0, 0.0};
    matrix *y = column(yv, 2);
    matrix *dz = create_matrix(1, 2);
    float a[] = {0.8, 0.4};
    float z[] = {-2.0, 3.0};

    // Linear output: act' = 1.
    model *m = fake_model(LOSS_MSE, NONE, a, z, 2);
    loss_derivative(m, y, dz);
    for (size_t i = 0; i < 2; i++)
        CHECK(near(dz->values[i], 2.0 * (a[i] - yv[i])));
    destroy_model(m);

    // Sigmoid output: scaled by sigma'(z).
    m = fake_model(LOSS_MSE, SIG, a, z, 2);
    loss_derivative(m, y, dz);
    for (size_t i = 0; i < 2; i++) {
        float s = sig(z[i]);
        CHECK(near(dz->values[i], 2.0 * (a[i] - yv[i]) * s * (1.0 - s)));
    }
    destroy_model(m);

    // ReLU output: z < 0 kills the gradient, z > 0 keeps it.
    m = fake_model(LOSS_MSE, RELU, a, z, 2);
    loss_derivative(m, y, dz);
    CHECK(near(dz->values[0], 0.0));
    CHECK(near(dz->values[1], 2.0 * (a[1] - yv[1])));
    destroy_model(m);

    free_matrix(dz);
    free_matrix(y);
}

int main(void) {
    printf("Running loss tests...\n");

    test_compute_loss_invalid();
    test_compute_loss_mse();
    test_compute_loss_bce();
    test_compute_loss_cce();
    test_loss_derivative_cce();
    test_loss_derivative_bce();
    test_loss_derivative_mse();

    printf(check_failures ? "loss tests FAILED\n"
                          : "All loss tests passed\n");
    return CHECK_SUMMARY();
}
