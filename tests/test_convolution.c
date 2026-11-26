#include <processing/convolution.h>
#include "check.h"

// 2D array of shape {w, h}, values set with get_array_elt
static array *make_array(size_t w, size_t h) {
    size_t *shape = malloc(2 * sizeof(size_t));
    if (!shape) return NULL;
    shape[0] = w;
    shape[1] = h;
    array *a = create_array(shape, 2);
    if (!a) free(shape);
    return a;
}

// image(x, y) = x + 3 * y, so a 3x3 image holds 0..8
static array *make_numbered_image(void) {
    array *img = make_array(3, 3);
    if (!img) return NULL;
    size_t pos[2];
    for (size_t y = 0; y < 3; y++)
        for (size_t x = 0; x < 3; x++) {
            pos[0] = x;
            pos[1] = y;
            *get_array_elt(img, pos) = (float)(x + 3 * y);
        }
    return img;
}

static array *make_ones_kernel(size_t w, size_t h) {
    array *k = make_array(w, h);
    if (!k) return NULL;
    for (size_t i = 0; i < k->size; i++) k->values[i] = 1.0f;
    return k;
}

static int test_filter(void) {
    array *img = make_numbered_image();
    array *kernel = make_ones_kernel(2, 2);
    CHECK(img && kernel);
    if (!img || !kernel) return 1;

    // window at (0,0): 0 + 1 + 3 + 4
    CHECK(filter(img, kernel, 0, 0) == 8.0f);
    // window at (1,1): 4 + 5 + 7 + 8
    CHECK(filter(img, kernel, 1, 1) == 24.0f);

    free_array(img);
    free_array(kernel);
    return 0;
}

static int test_convolution_stride_1(void) {
    array *img = make_numbered_image();
    array *kernel = make_ones_kernel(2, 2);
    CHECK(img && kernel);
    if (!img || !kernel) return 1;

    array *out = convolution(img, kernel, 1);
    CHECK(out);
    if (!out) return 1;
    CHECK(out->dimension == 2);
    CHECK(out->shape[0] == 2);
    CHECK(out->shape[1] == 2);

    size_t pos[2];
    pos[0] = 0; pos[1] = 0;
    CHECK(*get_array_elt(out, pos) == 8.0f);
    pos[0] = 1; pos[1] = 0;
    CHECK(*get_array_elt(out, pos) == 12.0f);
    pos[0] = 0; pos[1] = 1;
    CHECK(*get_array_elt(out, pos) == 20.0f);
    pos[0] = 1; pos[1] = 1;
    CHECK(*get_array_elt(out, pos) == 24.0f);

    free_array(out);
    free_array(img);
    free_array(kernel);
    return 0;
}

static int test_convolution_stride_2(void) {
    array *img = make_numbered_image();
    array *kernel = make_ones_kernel(2, 2);
    CHECK(img && kernel);
    if (!img || !kernel) return 1;

    // (3 - 2) / 2 + 1 = 1 window, the one at (0,0)
    array *out = convolution(img, kernel, 2);
    CHECK(out);
    if (!out) return 1;
    CHECK(out->shape[0] == 1);
    CHECK(out->shape[1] == 1);
    CHECK(out->values[0] == 8.0f);

    free_array(out);
    free_array(img);
    free_array(kernel);
    return 0;
}

static int test_convolution_invalid(void) {
    array *img = make_numbered_image();
    array *kernel = make_ones_kernel(2, 2);
    CHECK(img && kernel);
    if (!img || !kernel) return 1;

    CHECK(!convolution(NULL, kernel, 1));
    CHECK(!convolution(img, NULL, 1));
    CHECK(!convolution(img, kernel, 0));

    free_array(img);
    free_array(kernel);
    return 0;
}

int main(void) {
    if (test_filter()) return 1;
    if (test_convolution_stride_1()) return 1;
    if (test_convolution_stride_2()) return 1;
    if (test_convolution_invalid()) return 1;

    printf(check_failures ? "Test convolution FAILED\n"
        : "Test convolution passed\n");
    return CHECK_SUMMARY();
}
