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

// Samples [1, 1] and [0, -1]: layer 0 gives [[5, 5], [0, 0]] after RELU.
static matrix *known_input(void) {
    double x[] = {1, 1, 0, -1};
    return from_values(2, 2, x);
}

static void test_create(void) {
    CHECK(create_model(0, 4, LOSS_MSE) == NULL);
    CHECK(create_model(4, 0, LOSS_MSE) == NULL);
    CHECK(create_model(MAX_INPUT_SIZE + 1, 4, LOSS_MSE) == NULL);
    CHECK(create_model(4, MAX_INPUT_SIZE + 1, LOSS_MSE) == NULL);

    model *m = create_model(3, 5, LOSS_BCE);
    CHECK(m != NULL);
    CHECK_EQ(m->input_width, 3);
    CHECK_EQ(m->input_height, 5);
    CHECK_EQ(m->loss, LOSS_BCE);
    CHECK_EQ(m->nb_layers, 0);
    CHECK(m->layers == NULL);
    destroy_model(m);
}

static void test_add_layer(void) {
    model *m = create_model(2, 2, LOSS_MSE);
    layer *l1 = create_layer(4, RELU);
    layer *l2 = create_layer(3, RELU);
    layer *l3 = create_layer(1, SIG);

    CHECK_EQ(add_layer(NULL, l1), 1);
    CHECK_EQ(add_layer(m, NULL), 1);
    CHECK_EQ(m->nb_layers, 0);

    CHECK_EQ(add_layer(m, l1), 0);
    CHECK_EQ(add_layer(m, l2), 0);
    CHECK_EQ(add_layer(m, l3), 0);
    CHECK_EQ(m->nb_layers, 3);
    CHECK(m->layers[0] == l1);
    CHECK(m->layers[1] == l2);
    CHECK(m->layers[2] == l3);

    destroy_model(m);   // also destroys the layers
}

static void test_destroy(void) {
    destroy_model(NULL);

    model *no_layer = create_model(2, 2, LOSS_MSE);
    destroy_model(no_layer);

    // With caches filled by a forward pass.
    model *m = known_model(LOSS_MSE);
    matrix *x = known_input();
    free_matrix(forward_propagation(m, x));
    free_matrix(x);
    destroy_model(m);
}

static void test_init(void) {
    CHECK_EQ(init_model(NULL), 1);

    model *empty = create_model(2, 2, LOSS_MSE);
    CHECK_EQ(init_model(empty), 1);
    destroy_model(empty);

    model *m = create_model(2, 4, LOSS_BCE);
    add_layer(m, create_layer(16, RELU));
    add_layer(m, create_layer(1, SIG));
    CHECK_EQ(init_model(m), 0);

    // Each layer takes the output shape of the previous one.
    CHECK_EQ(m->layers[0]->input_width, 2);
    CHECK_EQ(m->layers[0]->input_height, 4);
    CHECK_EQ(m->layers[0]->output_width, 16);
    CHECK_EQ(m->layers[0]->output_height, 4);
    CHECK_EQ(m->layers[1]->input_width, 16);
    CHECK_EQ(m->layers[1]->input_height, 4);
    CHECK_EQ(m->layers[1]->output_width, 1);
    CHECK_EQ(m->layers[1]->output_height, 4);
    CHECK_EQ(m->layers[1]->weights->width, 1);
    CHECK_EQ(m->layers[1]->weights->height, 16);

    CHECK_EQ(m->output_width, 1);
    CHECK_EQ(m->output_height, 4);

    destroy_model(m);
}

static void test_summary(void) {
    model *m = known_model(LOSS_MSE);
    summary(m);     // output only, must not crash
    destroy_model(m);
}

static void test_forward(void) {
    model *m = known_model(LOSS_MSE);

    // Wrong input shape.
    matrix *bad = create_matrix(3, 2);
    CHECK(forward_propagation(m, bad) == NULL);
    free_matrix(bad);
    bad = create_matrix(2, 3);
    CHECK(forward_propagation(m, bad) == NULL);
    free_matrix(bad);

    matrix *x = known_input();
    matrix *out = forward_propagation(m, x);
    CHECK(out != NULL);
    CHECK_EQ(out->width, 1);
    CHECK_EQ(out->height, 2);
    CHECK(near(out->values[0], 10.0));
    CHECK(near(out->values[1], 0.0));

    // The last layer caches the prediction used by the loss.
    CHECK(matrix_compare(m->layers[1]->last_act, out) == 0);

    free_matrix(out);
    free_matrix(x);
    destroy_model(m);
}

int main(void) {
    printf("Running model tests...\n");

    test_create();
    test_add_layer();
    test_destroy();
    test_init();
    test_summary();
    test_forward();

    printf(check_failures ? "model tests FAILED\n"
                          : "All model tests passed\n");
    return CHECK_SUMMARY();
}
