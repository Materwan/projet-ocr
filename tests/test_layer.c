#include <ai/layer.h>

#include "check.h"

static int near(float a, float b) {
    return fabs(a - b) < 1e-9;
}

static float sig(float x) {
    return 1.0 / (1.0 + exp(-x));
}

// 2 inputs -> 2 units, weights [[1, 2], [3, 4]], bias [1, -1].
static layer *known_layer(activation_function act) {
    layer *l = create_layer(2, act);
    l->input_width = 2;
    l->input_height = 2;
    init_layer(l);

    float w[] = {1, 2, 3, 4};
    memcpy(l->weights->values, w, sizeof w);
    l->bias->values[0] = 1;
    l->bias->values[1] = -1;
    return l;
}

// Two samples: [1, 1] and [0, -1].
// z = x * W + b gives [[5, 5], [-2, -5]].
static matrix *known_input(void) {
    matrix *x = create_matrix(2, 2);
    float v[] = {1, 1, 0, -1};
    memcpy(x->values, v, sizeof v);
    return x;
}

static void test_create(void) {
    CHECK(create_layer(0, RELU) == NULL);
    CHECK(create_layer(MAX_UNITS + 1, RELU) == NULL);

    layer *big = create_layer(MAX_UNITS, NONE);
    CHECK(big != NULL);
    destroy_layer(big);

    layer *l = create_layer(8, SIG);
    CHECK(l != NULL);
    CHECK_EQ(l->units, 8);
    CHECK_EQ(l->act, SIG);
    CHECK(l->weights == NULL);
    CHECK(l->bias == NULL);
    CHECK(l->last_in == NULL);
    CHECK(l->last_z == NULL);
    CHECK(l->last_act == NULL);
    destroy_layer(l);
}

static void test_init(void) {
    CHECK_EQ(init_layer(NULL), 1);

    layer *l = create_layer(5, RELU);
    l->input_width = 3;
    l->input_height = 7;
    CHECK_EQ(init_layer(l), 0);

    CHECK_EQ(l->weights->width, 5);
    CHECK_EQ(l->weights->height, 3);
    CHECK_EQ(l->bias->width, 5);
    CHECK_EQ(l->bias->height, 1);
    CHECK_EQ(l->output_width, 5);
    CHECK_EQ(l->output_height, 7);

    float bound = sqrt(2.0 / 3.0);
    for (size_t i = 0; i < 15; i++)
        CHECK(fabs(l->weights->values[i]) <= bound);
    for (size_t i = 0; i < 5; i++)
        CHECK(near(l->bias->values[i], 0.0));

    destroy_layer(l);
}

static void test_destroy(void) {
    destroy_layer(NULL);

    // Fully populated layer: every cache gets freed.
    layer *l = known_layer(RELU);
    matrix *x = known_input();
    matrix *out = forward_layer(l, x);
    CHECK(out != NULL);
    free_matrix(out);
    free_matrix(x);
    destroy_layer(l);
}

static void test_forward(void) {
    matrix *x = known_input();

    layer *none = known_layer(NONE);
    matrix *out = forward_layer(none, x);
    CHECK(out != NULL);
    CHECK_EQ(out->width, 2);
    CHECK_EQ(out->height, 2);
    float expected_none[] = {5, 5, -2, -5};
    for (size_t i = 0; i < 4; i++)
        CHECK(near(out->values[i], expected_none[i]));

    // Caches used by back propagation.
    CHECK(none->last_in != x);
    CHECK(matrix_compare(none->last_in, x) == 0);
    CHECK(matrix_compare(none->last_z, out) == 0);
    CHECK(matrix_compare(none->last_act, out) == 0);
    free_matrix(out);

    // Second call replaces the caches.
    out = forward_layer(none, x);
    CHECK(out != NULL);
    free_matrix(out);
    destroy_layer(none);

    layer *relu = known_layer(RELU);
    out = forward_layer(relu, x);
    float expected_relu[] = {5, 5, 0, 0};
    for (size_t i = 0; i < 4; i++)
        CHECK(near(out->values[i], expected_relu[i]));
    // last_z is the value before the activation.
    CHECK(near(relu->last_z->values[2], -2));
    CHECK(near(relu->last_z->values[3], -5));
    free_matrix(out);
    destroy_layer(relu);

    layer *sigl = known_layer(SIG);
    out = forward_layer(sigl, x);
    float z[] = {5, 5, -2, -5};
    for (size_t i = 0; i < 4; i++)
        CHECK(near(out->values[i], sig(z[i])));
    free_matrix(out);
    destroy_layer(sigl);

    // SOFTMAX: each line is a softmax of its z over the units. z is
    // [[5, 5], [-2, -5]], so line 0 is uniform and line 1 is
    // [1, e^-3] / (1 + e^-3).
    layer *softl = known_layer(SOFTMAX);
    out = forward_layer(softl, x);
    float p = 1.0 / (1.0 + exp(-3.0));
    float expected_soft[] = {0.5, 0.5, p, 1.0 - p};
    for (size_t i = 0; i < 4; i++)
        CHECK(fabs(out->values[i] - expected_soft[i]) < 1e-6);
    CHECK(near(softl->last_z->values[2], -2));
    CHECK(fabs(softl->last_act->values[2] - p) < 1e-6);
    free_matrix(out);
    destroy_layer(softl);

    // Input width does not match the weights.
    matrix *bad = create_matrix(3, 2);
    layer *l = known_layer(NONE);
    CHECK(forward_layer(l, bad) == NULL);
    free_matrix(bad);
    destroy_layer(l);

    free_matrix(x);
}

int main(void) {
    printf("Running layer tests...\n");

    test_create();
    test_init();
    test_destroy();
    test_forward();

    printf(check_failures ? "layer tests FAILED\n"
                          : "All layer tests passed\n");
    return CHECK_SUMMARY();
}
