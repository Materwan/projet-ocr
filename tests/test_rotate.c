#include <image/rotate.h>
#include <math.h>
#include <stdlib.h>
#include "check.h"

#define PAGE_W 400
#define PAGE_H 300
#define LINE_GAP 20
#define LINE_HEIGHT 4
#define MARGIN 40

// White page with horizontal black text lines, like a scanned document
static Image *make_page(void) {
    Image *img = calloc(1, sizeof(Image));
    if (!img) return NULL;
    img->width = PAGE_W;
    img->height = PAGE_H;
    img->color_pixels = malloc(PAGE_W * PAGE_H * sizeof(ColoredPixel));
    if (!img->color_pixels) {
        free(img);
        return NULL;
    }
    for (size_t y = 0; y < PAGE_H; y++) {
        for (size_t x = 0; x < PAGE_W; x++) {
            int black = y % LINE_GAP < LINE_HEIGHT
                && x >= MARGIN && x < PAGE_W - MARGIN;
            unsigned char v = black ? 0 : 255;
            img->color_pixels[y * PAGE_W + x] = (ColoredPixel){ v, v, v, 255 };
        }
    }
    return img;
}

static int test_rotate_invalid(void) {
    CHECK(rotate_image(NULL, 10.0f) == -1);

    Image *img = make_page();
    CHECK(img);
    if (!img) return 1;
    free(img->color_pixels);
    img->color_pixels = NULL;
    CHECK(rotate_image(img, 10.0f) == -1);
    free_image(img);
    return 0;
}

static int test_rotate_size(void) {
    // no rotation keeps the page as it is
    Image *img = make_page();
    CHECK(img);
    if (!img) return 1;
    CHECK(rotate_image(img, 0.0f) == 0);
    CHECK_EQ(img->width, PAGE_W);
    CHECK_EQ(img->height, PAGE_H);
    free_image(img);

    // a quarter turn swaps the sides
    img = make_page();
    CHECK(img);
    if (!img) return 1;
    CHECK(rotate_image(img, 90.0f) == 0);
    CHECK_EQ(img->width, PAGE_H);
    CHECK_EQ(img->height, PAGE_W);
    free_image(img);
    return 0;
}

static int test_deskew_invalid(void) {
    float angle = 0.0f;
    CHECK(deskew_image(NULL, &angle) == 1);
    return 0;
}

static int test_deskew_straight(void) {
    Image *img = make_page();
    CHECK(img);
    if (!img) return 1;

    float angle = 99.0f;
    CHECK(deskew_image(img, &angle) == 0);
    CHECK(fabsf(angle) < 0.1f);
    CHECK_EQ(img->width, PAGE_W);
    CHECK_EQ(img->height, PAGE_H);
    free_image(img);
    return 0;
}

static int test_deskew_skewed(void) {
    Image *img = make_page();
    CHECK(img);
    if (!img) return 1;

    // turn the page clockwise, its lines now slope down
    CHECK(rotate_image(img, 3.0f) == 0);

    float angle = 0.0f;
    CHECK(deskew_image(img, &angle) == 0);
    CHECK(fabsf(angle - 3.0f) < 0.3f);

    // once straightened, a second pass finds no skew
    float left = 99.0f;
    CHECK(deskew_image(img, &left) == 0);
    CHECK(fabsf(left) < 0.1f);
    free_image(img);
    return 0;
}

int main(void) {
    if (test_rotate_invalid()) return 1;
    if (test_rotate_size()) return 1;
    if (test_deskew_invalid()) return 1;
    if (test_deskew_straight()) return 1;
    if (test_deskew_skewed()) return 1;

    printf(check_failures ? "Test rotate FAILED\n" : "Test rotate passed\n");
    return CHECK_SUMMARY();
}
