#include <ai/layer.h>

#include "check.h"

static int near(double a, double b) {
    return fabs(a - b) < 1e-9;
}

static double sig(double x) {
    return 1.0 / (1.0 + exp(-x));
}

// A layer with a faked last_z: apply_activation_derivative only reads it.
static layer *layer_with_z(activation_function act, const double *z) {
    layer *l = create_layer(3, act);
    l->last_z = create_matrix(3, 2);
    memcpy(l->last_z->values, z, sizeof(double) * 6);
    return l;
}

// 3 columns, 2 lines, distinct values: a swapped (x, y) would show.
static matrix *gradient(void) {
    double g[] = {1, 2, 3, 4, 5, 6};
    matrix *m = create_matrix(3, 2);
    memcpy(m->values, g, sizeof g);
    return m;
}

static void test_relu(void) {
    CHECK(near(ReLu(2.5), 2.5));
    CHECK(near(ReLu(-2.5), 0.0));
    CHECK(near(ReLu(0.0), 0.0));
}

static void test_sigmoid(void) {
    CHECK(near(sigmoid(0.0), 0.5));
    CHECK(near(sigmoid(2.0), 0.8807970779778823));
    CHECK(near(sigmoid(-2.0), 1.0 - sigmoid(2.0)));

    // Saturates without leaving [0, 1] or producing nan.
    CHECK(sigmoid(50.0) > 1.0 - 1e-9);
    CHECK(sigmoid(-50.0) < 1e-9);
    CHECK(sigmoid(1000.0) <= 1.0);
    CHECK(sigmoid(-1000.0) >= 0.0);
}

static void test_activation_derivative(void) {
    CHECK(near(activation_derivative(RELU, 2.0), 1.0));
    CHECK(near(activation_derivative(RELU, -2.0), 0.0));
    CHECK(near(activation_derivative(RELU, 0.0), 0.0));

    CHECK(near(activation_derivative(SIG, 0.0), 0.25));
    CHECK(near(activation_derivative(SIG, 2.0),
        sig(2.0) * (1.0 - sig(2.0))));
    CHECK(near(activation_derivative(SIG, -2.0),
        activation_derivative(SIG, 2.0)));
    CHECK(activation_derivative(SIG, 50.0) < 1e-9);

    CHECK(near(activation_derivative(NONE, 3.0), 1.0));
    CHECK(near(activation_derivative(NONE, -3.0), 1.0));
}

static void test_apply_activation_derivative(void) {
    double z[] = {1, -1, 2, -2, 3, 0};

    // RELU: gradient is masked where z <= 0.
    layer *l = layer_with_z(RELU, z);
    matrix *dz = gradient();
    apply_activation_derivative(l, dz);
    double relu[] = {1, 0, 3, 0, 5, 0};
    for (size_t i = 0; i < 6; i++)
        CHECK(near(dz->values[i], relu[i]));
    free_matrix(dz);
    destroy_layer(l);

    // SIG: gradient is scaled by sigma'(z).
    l = layer_with_z(SIG, z);
    dz = gradient();
    apply_activation_derivative(l, dz);
    for (size_t i = 0; i < 6; i++)
        CHECK(near(dz->values[i],
            (double)(i + 1) * sig(z[i]) * (1.0 - sig(z[i]))));
    free_matrix(dz);
    destroy_layer(l);

    // NONE leaves the gradient untouched.
    l = layer_with_z(NONE, z);
    dz = gradient();
    apply_activation_derivative(l, dz);
    for (size_t i = 0; i < 6; i++)
        CHECK(near(dz->values[i], (double)(i + 1)));
    free_matrix(dz);
    destroy_layer(l);

    // No forward pass yet: nothing to derive from, nothing changes.
    l = create_layer(3, RELU);
    dz = gradient();
    apply_activation_derivative(l, dz);
    for (size_t i = 0; i < 6; i++)
        CHECK(near(dz->values[i], (double)(i + 1)));
    free_matrix(dz);
    destroy_layer(l);
}

int main(void) {
    printf("Running activation tests...\n");

    test_relu();
    test_sigmoid();
    test_activation_derivative();
    test_apply_activation_derivative();

    printf(check_failures ? "activation tests FAILED\n"
                          : "All activation tests passed\n");
    return CHECK_SUMMARY();
}
