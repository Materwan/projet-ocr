#include <ai/model.h>

#include "check.h"

static int near(double a, double b) {
    return fabs(a - b) < 1e-9;
}

static double sig(double x) {
    return 1.0 / (1.0 + exp(-x));
}

static matrix *column(const double *v, size_t n) {
    matrix *m = create_matrix(1, n);
    memcpy(m->values, v, sizeof(double) * n);
    return m;
}

// One output unit, n samples. Fakes a forward pass by writing the layer
// caches directly (z may be NULL when the loss does not need it).
static model *fake_model(loss_function loss, activation_function act,
                         const double *a, const double *z, size_t n) {
    model *m = create_model(1, n, loss);
    add_layer(m, create_layer(1, act));
    m->layers[0]->last_act = column(a, n);
    if (z) m->layers[0]->last_z = column(z, n);
    return m;
}

static void test_compute_loss_invalid(void) {
    double a[] = {0.5};
    double yv[] = {1.0};
    matrix *y = column(yv, 1);
    model *m = fake_model(LOSS_MSE, SIG, a, NULL, 1);

    CHECK(compute_loss(NULL, y) < 0);
    CHECK(compute_loss(m, NULL) < 0);

    // Expected values with another size than the prediction.
    double yv2[] = {1.0, 0.0};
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
    double a[] = {0.5, 1.0, 0.2};
    double yv[] = {0.0, 1.0, 1.0};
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
    double yv[] = {1.0, 0.0};
    matrix *y = column(yv, 2);

    double a[] = {0.9, 0.1};
    model *m = fake_model(LOSS_BCE, SIG, a, NULL, 2);
    CHECK(near(compute_loss(m, y), -log(0.9)));
    destroy_model(m);

    double half[] = {0.5, 0.5};
    m = fake_model(LOSS_BCE, SIG, half, NULL, 2);
    CHECK(near(compute_loss(m, y), log(2.0)));
    destroy_model(m);

    // Saturated predictions are clamped: the loss stays finite.
    // 1 - LOSS_EPS is not exact in a double (1 - p loses ~4 digits), so
    // the comparison with -log(LOSS_EPS) needs a looser tolerance.
    double wrong[] = {0.0, 1.0};
    m = fake_model(LOSS_BCE, SIG, wrong, NULL, 2);
    double loss = compute_loss(m, y);
    CHECK(isfinite(loss));
    CHECK(fabs(loss + log(LOSS_EPS)) < 1e-3);
    destroy_model(m);

    double exact[] = {1.0, 0.0};
    m = fake_model(LOSS_BCE, SIG, exact, NULL, 2);
    CHECK(compute_loss(m, y) < 1e-9);
    destroy_model(m);

    free_matrix(y);
}

static void test_loss_derivative_bce(void) {
    double a[] = {0.9, 0.3, 0.5};
    double yv[] = {1.0, 0.0, 1.0};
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
    double yv[] = {1.0, 0.0};
    matrix *y = column(yv, 2);
    matrix *dz = create_matrix(1, 2);
    double a[] = {0.8, 0.4};
    double z[] = {-2.0, 3.0};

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
        double s = sig(z[i]);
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
    test_loss_derivative_bce();
    test_loss_derivative_mse();

    printf(check_failures ? "loss tests FAILED\n"
                          : "All loss tests passed\n");
    return CHECK_SUMMARY();
}
