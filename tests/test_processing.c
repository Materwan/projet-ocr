#include <processing/processing.h>
#include "check.h"

#define OUTPUT "build/tests/processing_out.png"

// The output must contain red pixels: the frame drawn around each letter
static int has_red_pixel(const char *filename) {
    Image *img = load_image(filename);
    if (!img) return 0;
    int found = 0;
    for (size_t i = 0; i < img->width * img->height && !found; i++) {
        ColoredPixel p = img->color_pixels[i];
        found = (p.r == 255 && p.g == 0 && p.b == 0);
    }
    free_image(img);
    return found;
}

static int test_pipeline_success(void) {
    size_t size = 0;
    remove(OUTPUT);
    CHECK(!process_image("images/level_1_image_1.png", OUTPUT, &size));

    Image *out = load_image(OUTPUT);
    CHECK(out);
    if (out) free_image(out);

    CHECK(has_red_pixel(OUTPUT));
    remove(OUTPUT);
    return 0;
}

static int test_pipeline_failure(void) {
    size_t size = 0;
    // missing input
    CHECK(process_image("images/does_not_exist.png", OUTPUT, &size) != 0);
    // output directory does not exist: saving fails
    CHECK(process_image("images/level_1_image_1.png",
        "/nonexistent_dir/out.png", &size) != 0);
    return 0;
}

// A letter in the bottom right corner: the frame stays inside the image
static int test_draw_on_border(void) {
    ColoredPixel pixels[4 * 4] = { 0 };
    Image img = { .width = 4, .height = 4, .color_pixels = pixels };
    Rect row[1] = { { .x = 2, .y = 2, .w = 2, .h = 2 } };
    Rect *rows[1] = { row };
    Grid grid = { .width = 1, .height = 1, .rectangles = rows };
    Words_to_Search words = { 0 };

    draw_detection(&img, &grid, &words);

    CHECK_EQ(pixels[3 * 4 + 3].r, 255);
    CHECK_EQ(pixels[0].r, 0);
    return 0;
}

int main(void) {
    if (test_draw_on_border()) return 1;
    if (test_pipeline_success()) return 1;
    if (test_pipeline_failure()) return 1;
    CHECK(1);
    printf(check_failures ? "Test processing FAILED\n"
        : "Test processing passed\n");
    return CHECK_SUMMARY();
}
