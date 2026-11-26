#include <processing/get_grid.h>
#include "check.h"

static array *make_array(size_t rows, size_t cols) {
    size_t *shape = malloc(2 * sizeof(size_t));
    if (!shape) return NULL;
    shape[0] = rows;
    shape[1] = cols;
    array *a = create_array(shape, 2);
    if (!a) free(shape);
    return a;
}

static void set_black(array *a, size_t row, size_t col) {
    size_t pos[2] = { row, col };
    *get_array_elt(a, pos) = 1.0f;
}

// 100x100 binary image: black horizontal lines at rows 10, 40, 70 and
// black vertical lines at columns 10, 40, 70. Cells are 2x2.
static array *make_grid_image(void) {
    array *a = make_array(100, 100);
    if (!a) return NULL;
    for (size_t i = 0; i < a->size; i++) a->values[i] = 0.0f;
    size_t lines[3] = { 10, 40, 70 };
    for (size_t k = 0; k < 3; k++)
        for (size_t i = 0; i < 100; i++) {
            set_black(a, lines[k], i);
            set_black(a, i, lines[k]);
        }
    return a;
}

static void free_grid(Grid *grid) {
    if (!grid) return;
    if (grid->images) {
        for (size_t r = 0; r < grid->height; r++) {
            if (!grid->images[r]) continue;
            for (size_t c = 0; c < grid->width; c++)
                free(grid->images[r][c].binary_pixels);
            free(grid->images[r]);
        }
        free(grid->images);
    }
    for (size_t r = 0; r < grid->height; r++) free(grid->rectangles[r]);
    free(grid->rectangles);
    free(grid);
}

static int test_black_pixel_counts(void) {
    // shape {2, 3}; black at (0,0), (1,0), (1,2)
    array *a = make_array(2, 3);
    CHECK(a);
    if (!a) return 1;
    for (size_t i = 0; i < a->size; i++) a->values[i] = 0.0f;
    set_black(a, 0, 0);
    set_black(a, 1, 0);
    set_black(a, 1, 2);

    size_t *per_line = get_number_black_pixel_per_line(a);
    CHECK(per_line);
    if (per_line) {
        CHECK(per_line[0] == 2);
        CHECK(per_line[1] == 0);
        CHECK(per_line[2] == 1);
        free(per_line);
    }

    size_t *per_col = get_number_black_pixel_per_column(a);
    CHECK(per_col);
    if (per_col) {
        CHECK(per_col[0] == 1);
        CHECK(per_col[1] == 2);
        free(per_col);
    }

    CHECK(!get_number_black_pixel_per_line(NULL));
    CHECK(!get_number_black_pixel_per_column(NULL));

    free_array(a);
    return 0;
}

static int test_detect_line_column(void) {
    size_t sum[5] = { 0, 9, 2, 9, 9 };
    size_t out[5];
    CHECK(detect_line_column(sum, 5, out, 9) == 3);
    CHECK(out[0] == 1 && out[1] == 3 && out[2] == 4);
    CHECK(detect_line_column(sum, 5, out, 100) == 0);
    CHECK(detect_line_column(NULL, 5, out, 1) == 0);
    return 0;
}

static int test_regroup(void) {
    size_t g[5] = { 3, 4, 5, 9, 10 };
    CHECK(regroup(g, 5) == 2);
    CHECK(g[0] == 5);
    CHECK(g[1] == 10);
    return 0;
}

static int test_get_distance(void) {
    size_t g[3] = { 2, 5, 9 };
    size_t *d = get_distance(g, 3);
    CHECK(d);
    if (d) {
        CHECK(d[0] == 3);
        CHECK(d[1] == 4);
        free(d);
    }
    CHECK(!get_distance(g, 1));
    CHECK(!get_distance(NULL, 3));
    return 0;
}

static int test_occurence(void) {
    // 30 appears 3 times within a margin of 2, 100 once
    size_t d[4] = { 30, 31, 100, 29 };
    CHECK(occurence(d, 4, 2) == 30);
    CHECK(occurence(NULL, 4, 2) == 0);
    return 0;
}

static int test_delete_in_grid(void) {
    size_t g[4] = { 1, 5, 9, 14 };
    size_t d[3] = { 4, 4, 5 };
    // deleting index 1 merges the distances on both sides of 5
    CHECK(delete_in_grid(g, 4, d, 1) == 3);
    CHECK(g[0] == 1 && g[1] == 9 && g[2] == 14);
    CHECK(d[0] == 8 && d[1] == 5);
    CHECK(delete_in_grid(NULL, 4, d, 1) == 4);
    return 0;
}

static int test_all_equal(void) {
    size_t same[3] = { 30, 31, 29 };
    CHECK(all_equal(same, 3, 30, 2) == 4);
    // first gap off the value is at index 1
    size_t diff[3] = { 30, 80, 31 };
    CHECK(all_equal(diff, 3, 30, 2) == 1);
    CHECK(all_equal(NULL, 3, 30, 2) == 4);
    return 0;
}

static int test_clean(void) {
    // 10 and 11 are one thick line: regroup merges them into 11
    size_t merged[5] = { 10, 11, 40, 70, 100 };
    CHECK(clean(merged, 5, 5) == 4);
    CHECK(merged[0] == 11 && merged[1] == 40);
    CHECK(merged[2] == 70 && merged[3] == 100);

    // 95 breaks the 30 spacing: it is dropped as trailing noise
    size_t noisy[5] = { 0, 30, 60, 90, 95 };
    CHECK(clean(noisy, 5, 5) == 4);
    CHECK(noisy[3] == 90);

    CHECK(!clean(NULL, 5, 5));
    return 0;
}

static int test_get_clean_line_and_column(void) {
    array *a = make_grid_image();
    CHECK(a);
    if (!a) return 1;

    size_t grid_l[100];
    size_t size_l = get_clean_line(a, grid_l, 0.5, 50);
    CHECK(size_l == 3);
    CHECK(grid_l[0] == 10 && grid_l[1] == 40 && grid_l[2] == 70);

    size_t grid_c[100];
    size_t size_c = get_clean_column(a, grid_c, 0.5, 50);
    CHECK(size_c == 3);
    CHECK(grid_c[0] == 10 && grid_c[1] == 40 && grid_c[2] == 70);

    CHECK(!get_clean_line(a, grid_l, 1.5, 50));
    CHECK(!get_clean_column(NULL, grid_c, 0.5, 50));

    free_array(a);
    return 0;
}

static int test_get_grid(void) {
    array *a = make_grid_image();
    CHECK(a);
    if (!a) return 1;

    Grid *grid = get_grid(a);
    CHECK(grid);
    if (grid) {
        CHECK(grid->width == 2);
        CHECK(grid->height == 2);
        CHECK(grid->images == NULL);
        // cells sit between the lines, one pixel inside each line
        CHECK(grid->rectangles[0][0].x == 11);
        CHECK(grid->rectangles[0][0].y == 11);
        CHECK(grid->rectangles[0][0].w == 29);
        CHECK(grid->rectangles[0][0].h == 29);
        CHECK(grid->rectangles[1][1].x == 41);
        CHECK(grid->rectangles[1][1].y == 41);
        free_grid(grid);
    }
    free_array(a);

    // blank image: no line, so no grid
    array *blank = make_array(100, 100);
    CHECK(blank);
    if (!blank) return 1;
    for (size_t i = 0; i < blank->size; i++) blank->values[i] = 0.0f;
    CHECK(!get_grid(blank));
    CHECK(!get_grid(NULL));
    free_array(blank);
    return 0;
}

int main(void) {
    if (test_black_pixel_counts()) return 1;
    if (test_detect_line_column()) return 1;
    if (test_regroup()) return 1;
    if (test_get_distance()) return 1;
    if (test_occurence()) return 1;
    if (test_delete_in_grid()) return 1;
    if (test_all_equal()) return 1;
    if (test_clean()) return 1;
    if (test_get_clean_line_and_column()) return 1;
    if (test_get_grid()) return 1;

    printf(check_failures ? "Test get_grid FAILED\n"
        : "Test get_grid passed\n");
    return CHECK_SUMMARY();
}
