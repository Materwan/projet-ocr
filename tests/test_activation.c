#include <ai/layer.h>

#include "check.h"

static int near(float a, float b) {
    return fabs(a - b) < 1e-6;
}

static float sig(float x) {
    return 1.0 / (1.0 + exp(-x));
}

// A layer with a faked last_z: apply_activation_derivative only reads it.
static layer *layer_with_z(activation_function act, const float *z) {
    layer *l = create_layer(3, act);
    l->last_z = create_matrix(3, 2);
    memcpy(l->last_z->values, z, sizeof(float) * 6);
    return l;
}

// 3 columns, 2 lines, distinct values: a swapped (x, y) would show.
static matrix *gradient(void) {
    float g[] = {1, 2, 3, 4, 5, 6};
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

// Reference softmax of the i-th value of a line, in double.
static double soft(const float *line, size_t n, size_t i) {
    double sum = 0.0;
    for (size_t j = 0; j < n; j++) sum += exp(line[j]);
    return exp(line[i]) / sum;
}

static void test_softmax(void) {
    // Two independent lines: uniform values give 1 / 3, and each line sums
    // to 1 with the biggest value staying the biggest.
    float v[] = {0, 0, 0, 1, 2, 3};
    matrix *m = create_matrix(3, 2);
    memcpy(m->values, v, sizeof v);
    softmax(m);
    for (size_t y = 0; y < 2; y++) {
        float sum = 0.0;
        for (size_t x = 0; x < 3; x++) {
            CHECK(near(m->values[y * 3 + x], soft(v + y * 3, 3, x)));
            sum += m->values[y * 3 + x];
        }
        CHECK(near(sum, 1.0));
    }
    CHECK(near(m->values[0], 1.0 / 3.0));
    CHECK(m->values[3] < m->values[4] && m->values[4] < m->values[5]);
    free_matrix(m);

    // Huge values: exp() alone overflows (inf / inf = nan), the shift by
    // the max does not change the result. The second line is uniform.
    float big[] = {1000, 1001, 1002, -1000, -1000, -1000};
    float small[] = {0, 1, 2};
    m = create_matrix(3, 2);
    memcpy(m->values, big, sizeof big);
    softmax(m);
    for (size_t x = 0; x < 3; x++) {
        CHECK(near(m->values[x], soft(small, 3, x)));
        CHECK(near(m->values[3 + x], 1.0 / 3.0));
    }
    free_matrix(m);

    // A single unit per line is always certain.
    float one[] = {5, -3};
    m = create_matrix(1, 2);
    memcpy(m->values, one, sizeof one);
    softmax(m);
    CHECK(near(m->values[0], 1.0));
    CHECK(near(m->values[1], 1.0));
    free_matrix(m);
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
    float z[] = {1, -1, 2, -2, 3, 0};

    // RELU: gradient is masked where z <= 0.
    layer *l = layer_with_z(RELU, z);
    matrix *dz = gradient();
    apply_activation_derivative(l, dz);
    float relu[] = {1, 0, 3, 0, 5, 0};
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
            (float)(i + 1) * sig(z[i]) * (1.0 - sig(z[i]))));
    free_matrix(dz);
    destroy_layer(l);

    // NONE leaves the gradient untouched.
    l = layer_with_z(NONE, z);
    dz = gradient();
    apply_activation_derivative(l, dz);
    for (size_t i = 0; i < 6; i++)
        CHECK(near(dz->values[i], (float)(i + 1)));
    free_matrix(dz);
    destroy_layer(l);

    // No forward pass yet: nothing to derive from, nothing changes.
    l = create_layer(3, RELU);
    dz = gradient();
    apply_activation_derivative(l, dz);
    for (size_t i = 0; i < 6; i++)
        CHECK(near(dz->values[i], (float)(i + 1)));
    free_matrix(dz);
    destroy_layer(l);
}

int main(void) {
    printf("Running activation tests...\n");

    test_relu();
    test_sigmoid();
    test_softmax();
    test_activation_derivative();
    test_apply_activation_derivative();

    printf(check_failures ? "activation tests FAILED\n"
                          : "All activation tests passed\n");
    return CHECK_SUMMARY();
}
