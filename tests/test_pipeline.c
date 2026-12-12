#include <pipeline/pipeline.h>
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

static int test_detect_missing_file(void) {
    Detection d;
    CHECK(detect("images/does_not_exist.png", &d) != 0);
    return 0;
}

int main(void) {
    if (test_detect_level_1()) return 1;
    if (test_detect_missing_file()) return 1;
    printf(check_failures ? "Test pipeline FAILED\n"
        : "Test pipeline passed\n");
    return CHECK_SUMMARY();
}
