#include <pipeline/pipeline.h>
#include <image/rotate.h>
#include "check.h"

#include <string.h>

// The sample level 1 grid is 17 x 17 (see README)
static int test_detect_level_1(void) {
    Detection d;
    if (pipeline_init("./model")) return 1;
    if (detect("images/level_1_image_1.png", &d)) {
        pipeline_free();
        return 1;
    }
    CHECK_EQ(d.rows, 17);
    CHECK_EQ(d.cols, 17);
    CHECK_EQ(strlen(d.grid[0]), 17);
    CHECK(d.nb_words > 0);
    free_detection(&d);
    pipeline_free();
    return 0;
}

// A tilted copy of the same image gives the same grid: it is straightened
static int test_detect_tilted(void) {
    const char *tilted = "build/tests/pipeline_rotated.png";
    Image *image = load_image("images/level_1_image_1.png");
    CHECK(image);
    if (!image) return 1;
    CHECK(!rotate_image(image, 10.0f));
    CHECK(!save_image(image, tilted, COLOR));
    free_image(image);

    Detection straight, d;
    if (pipeline_init("./model")) return 1;
    int failed = detect("images/level_1_image_1.png", &straight);
    failed = failed || detect(tilted, &d);
    CHECK(!failed);
    if (!failed) {
        CHECK_EQ(d.rows, straight.rows);
        CHECK_EQ(d.cols, straight.cols);
        if (d.rows == straight.rows && d.cols == straight.cols) {
            size_t same = 0;
            for (size_t row = 0; row < d.rows; row++)
                for (size_t col = 0; col < d.cols; col++)
                    same += d.grid[row][col] == straight.grid[row][col];
            // resampling may change a few letters
            CHECK(100 * same >= 95 * d.rows * d.cols);
        }
        free_detection(&d);
        free_detection(&straight);
    }
    pipeline_free();
    remove(tilted);
    return 0;
}

static int test_detect_missing_file(void) {
    Detection d;
    CHECK(detect("images/does_not_exist.png", &d) != 0);
    return 0;
}

// Contrast stretches to the full range, cleaning leaves black and white
static int test_corrections(void) {
    ColoredPixel pixels[2] = { { 100, 100, 100, 255 }, { 150, 150, 150, 255 } };
    Image image = { .width = 2, .height = 1, .color_pixels = pixels };
    CHECK(!stretch_contrast(&image));
    CHECK_EQ(pixels[0].r, 0);
    CHECK_EQ(pixels[1].r, 255);
    CHECK(!clean_image(&image));
    CHECK(pixels[1].r == 0 || pixels[1].r == 255);
    free(image.gray_pixels);
    free(image.binary_pixels);
    return 0;
}

int main(void) {
    if (test_corrections()) return 1;
    if (test_detect_level_1()) return 1;
    if (test_detect_tilted()) return 1;
    if (test_detect_missing_file()) return 1;
    printf(check_failures ? "Test pipeline FAILED\n"
        : "Test pipeline passed\n");
    return CHECK_SUMMARY();
}
