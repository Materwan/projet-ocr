#include <ai/model.h>
#include <unistd.h>

#include "check.h"

static int near(float a, float b) {
    return fabs(a - b) < 1e-9;
}

static matrix *from_values(size_t width, size_t height, const float *v) {
    matrix *m = create_matrix(width, height);
    memcpy(m->values, v, sizeof(float) * width * height);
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

    float w0[] = {1, 2, 3, 4};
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
    float x[] = {1, 1, 0, -1};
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
    matrix *good = create_matrix(2, 3);
    matrix *out = forward_propagation(m, good);
    CHECK(out != NULL);
    free_matrix(good);
    free_matrix(out);

    matrix *x = known_input();
    out = forward_propagation(m, x);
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

// ----------------------------------------------------------------------------
// save / load
// ----------------------------------------------------------------------------

// Written in the current directory (tests run from the project root).
#define TMP_PATH "test_model.tmp"

static int matrices_near(matrix *a, matrix *b) {
    if (!a || !b) return 0;
    if (a->width != b->width || a->height != b->height) return 0;
    for (size_t i = 0; i < a->width * a->height; i++)
        if (!near(a->values[i], b->values[i])) return 0;
    return 1;
}

// Same shapes, same activations, same parameters.
static void check_same_model(model *a, model *b) {
    CHECK_EQ(b->input_width, a->input_width);
    CHECK_EQ(b->input_height, a->input_height);
    CHECK_EQ(b->output_width, a->output_width);
    CHECK_EQ(b->output_height, a->output_height);
    CHECK_EQ(b->loss, a->loss);
    CHECK_EQ(b->nb_layers, a->nb_layers);
    if (b->nb_layers != a->nb_layers) return;

    for (size_t i = 0; i < a->nb_layers; i++) {
        layer *la = a->layers[i];
        layer *lb = b->layers[i];

        CHECK_EQ(lb->units, la->units);
        CHECK_EQ(lb->act, la->act);
        CHECK_EQ(lb->input_width, la->input_width);
        CHECK_EQ(lb->input_height, la->input_height);
        CHECK_EQ(lb->output_width, la->output_width);
        CHECK_EQ(lb->output_height, la->output_height);
        CHECK(matrices_near(la->weights, lb->weights));
        CHECK(matrices_near(la->bias, lb->bias));
    }
}

static void write_bytes(const char *path, const char *bytes, size_t n) {
    FILE *f = fopen(path, "wb");
    CHECK(f != NULL);
    if (!f) return;
    CHECK_EQ(fwrite(bytes, 1, n, f), n);
    fclose(f);
}

// Keep only the first half of a file.
static void truncate_half(const char *path) {
    FILE *f = fopen(path, "rb");
    CHECK(f != NULL);
    if (!f) return;

    fseek(f, 0, SEEK_END);
    long size = ftell(f);
    rewind(f);

    char *buf = malloc((size_t)size + 1);
    CHECK_EQ(fread(buf, 1, (size_t)size, f), size);
    fclose(f);

    write_bytes(path, buf, (size_t)size / 2);
    free(buf);
}

static void check_load_fails(const char *path) {
    model *m = load_model(path);
    CHECK(m == NULL);
    destroy_model(m);   // no-op when NULL
}

static void test_save_invalid(void) {
    model *m = known_model(LOSS_MSE);

    CHECK_EQ(save_model(NULL, TMP_PATH), 1);
    CHECK_EQ(save_model(m, NULL), 1);
    // The directory does not exist: the file cannot be created.
    CHECK_EQ(save_model(m, "no_such_dir/model.tmp"), 1);

    destroy_model(m);
}

static void test_load_invalid(void) {
    CHECK(load_model(NULL) == NULL);
    check_load_fails("no_such_dir/model.tmp");

    write_bytes(TMP_PATH, "", 0);
    check_load_fails(TMP_PATH);

    const char junk[] = "this is not a model file\n";
    write_bytes(TMP_PATH, junk, sizeof junk - 1);
    check_load_fails(TMP_PATH);

    // A valid file cut in half.
    model *m = known_model(LOSS_MSE);
    CHECK_EQ(save_model(m, TMP_PATH), 0);
    destroy_model(m);
    truncate_half(TMP_PATH);
    check_load_fails(TMP_PATH);

    remove(TMP_PATH);
}

static void test_save_load(void) {
    model *m = known_model(LOSS_MSE);
    matrix *x = known_input();
    matrix *expected = forward_propagation(m, x);

    CHECK_EQ(save_model(m, TMP_PATH), 0);
    model *loaded = load_model(TMP_PATH);
    remove(TMP_PATH);
    CHECK(loaded != NULL);

    // Saving does not touch the model.
    matrix *again = forward_propagation(m, x);
    CHECK(matrices_near(again, expected));
    free_matrix(again);

    if (loaded) {
        check_same_model(m, loaded);

        // The copy does not share anything with the original.
        destroy_model(m);
        m = NULL;
        matrix *out = forward_propagation(loaded, x);
        CHECK(matrices_near(out, expected));
        CHECK(near(out->values[0], 10.0));
        CHECK(near(out->values[1], 0.0));
        free_matrix(out);
        destroy_model(loaded);
    }

    free_matrix(expected);
    free_matrix(x);
    destroy_model(m);
}

// Random parameters, every activation and a BCE loss: nothing is lost
// by the round trip (shapes, activations, precision of the values).
static void test_save_load_random(void) {
    srand(3);
    model *m = create_model(3, 4, LOSS_BCE);
    add_layer(m, create_layer(5, RELU));
    add_layer(m, create_layer(4, NONE));
    add_layer(m, create_layer(1, SIG));
    init_model(m);
    for (size_t l = 0; l < m->nb_layers; l++) {
        matrix *b = m->layers[l]->bias;
        for (size_t i = 0; i < b->width; i++) b->values[i] = get_random(1.0);
    }

    matrix *x = create_matrix(3, 4);
    for (size_t i = 0; i < 12; i++) x->values[i] = get_random(1.0);
    matrix *expected = forward_propagation(m, x);

    CHECK_EQ(save_model(m, TMP_PATH), 0);
    model *loaded = load_model(TMP_PATH);
    remove(TMP_PATH);
    CHECK(loaded != NULL);

    if (loaded) {
        check_same_model(m, loaded);
        matrix *out = forward_propagation(loaded, x);
        CHECK(matrices_near(out, expected));
        free_matrix(out);
        destroy_model(loaded);
    }

    free_matrix(expected);
    free_matrix(x);
    destroy_model(m);
}

// A second save replaces the first one instead of being appended to it.
static void test_save_overwrite(void) {
    model *big = known_model(LOSS_MSE);
    model *small = create_model(2, 1, LOSS_BCE);
    add_layer(small, create_layer(1, SIG));
    init_model(small);

    CHECK_EQ(save_model(big, TMP_PATH), 0);
    CHECK_EQ(save_model(small, TMP_PATH), 0);
    model *loaded = load_model(TMP_PATH);
    remove(TMP_PATH);
    CHECK(loaded != NULL);
    if (loaded) {
        check_same_model(small, loaded);
        destroy_model(loaded);
    }

    destroy_model(big);
    destroy_model(small);
}

// A file cut inside the last layer: the layers already read are freed and
// load_model gives up.
static void test_load_truncated(void) {
    model *m = create_model(2, 1, LOSS_MSE);
    add_layer(m, create_layer(3, RELU));
    add_layer(m, create_layer(1, SIG));
    init_model(m);
    CHECK_EQ(save_model(m, TMP_PATH), 0);
    destroy_model(m);

    FILE *file = fopen(TMP_PATH, "rb");
    fseek(file, 0, SEEK_END);
    long size = ftell(file);
    fclose(file);
    CHECK_EQ(truncate(TMP_PATH, size - 1), 0);

    CHECK(load_model(TMP_PATH) == NULL);
    remove(TMP_PATH);
}

int main(void) {
    printf("Running model tests...\n");

    test_create();
    test_add_layer();
    test_destroy();
    test_init();
    test_summary();
    test_forward();
    test_save_invalid();
    test_load_invalid();
    test_load_truncated();
    test_save_load();
    test_save_load_random();
    test_save_overwrite();

    printf(check_failures ? "model tests FAILED\n"
                          : "All model tests passed\n");
    return CHECK_SUMMARY();
}
