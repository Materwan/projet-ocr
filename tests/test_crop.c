#include <processing/crop.h>
#include "check.h"

// Blank binary image (all white), free with free_image
static Image *make_binary(size_t w, size_t h) {
    Image *img = calloc(1, sizeof(Image));
    if (!img) return NULL;
    img->width = w;
    img->height = h;
    img->binary_pixels = calloc(w * h, sizeof(BinaryPixel));
    if (!img->binary_pixels) {
        free(img);
        return NULL;
    }
    return img;
}

// Pixel (x, y) is black when (x + y) is even
static Image *make_checker(size_t w, size_t h) {
    Image *img = make_binary(w, h);
    if (!img) return NULL;
    for (size_t y = 0; y < h; y++)
        for (size_t x = 0; x < w; x++)
            img->binary_pixels[y * w + x].black = ((x + y) % 2 == 0);
    return img;
}

static int test_extract_letter(void) {
    Image *img = make_checker(4, 4);
    CHECK(img);
    if (!img) return 1;

    CHECK(!extract_letter(NULL, (Rect){ 0, 0, 1, 1 }));
    CHECK(!extract_letter(img, (Rect){ 0, 0, 0, 2 }));
    CHECK(!extract_letter(img, (Rect){ 0, 0, 2, 0 }));
    CHECK(!extract_letter(img, (Rect){ 3, 3, 2, 2 }));

    Image *cell = extract_letter(img, (Rect){ 1, 1, 2, 2 });
    CHECK(cell);
    if (!cell) return 1;
    CHECK(cell->width == 2);
    CHECK(cell->height == 2);
    // (1,1) even -> black, (2,1) odd, (1,2) odd, (2,2) even
    CHECK(cell->binary_pixels[0].black);
    CHECK(!cell->binary_pixels[1].black);
    CHECK(!cell->binary_pixels[2].black);
    CHECK(cell->binary_pixels[3].black);

    free_image(cell);
    free_image(img);
    return 0;
}

static int test_letter_normalize_size(void) {
    CHECK(!letter_normalize_size(NULL));

    // left half black, right half white
    Image *img = make_binary(2, 2);
    CHECK(img);
    if (!img) return 1;
    img->binary_pixels[0].black = true;
    img->binary_pixels[2].black = true;

    Image *res = letter_normalize_size(img);
    CHECK(res);
    if (!res) return 1;
    CHECK(res->width == LETTER_SIZE);
    CHECK(res->height == LETTER_SIZE);
    CHECK(res->binary_pixels[0].black);
    CHECK(res->binary_pixels[13].black);
    CHECK(!res->binary_pixels[14].black);
    CHECK(!res->binary_pixels[LETTER_SIZE * LETTER_SIZE - 1].black);

    free_image(res);
    free_image(img);
    return 0;
}

static int test_extract_all(void) {
    Image *img = make_checker(6, 4);
    CHECK(img);
    if (!img) return 1;

    // two cells side by side, each 3x4
    Rect row[2] = { { 0, 0, 3, 4 }, { 3, 0, 3, 4 } };
    Rect *rows[1] = { row };
    Grid grid = { .width = 2, .height = 1, .rectangles = rows,
                  .images = NULL };

    CHECK(!extract_all(img, &grid));
    CHECK(grid.images);
    if (grid.images) {
        CHECK(grid.images[0][0].width == 3);
        CHECK(grid.images[0][1].height == 4);
        // second cell starts at x = 3: (3,0) odd -> white
        CHECK(!grid.images[0][1].binary_pixels[0].black);
        for (size_t c = 0; c < grid.width; c++)
            free(grid.images[0][c].binary_pixels);
        free(grid.images[0]);
        free(grid.images);
    }

    // a cell outside the image makes the whole call fail
    Rect bad_row[1] = { { 5, 0, 3, 4 } };
    Rect *bad_rows[1] = { bad_row };
    Grid bad = { .width = 1, .height = 1, .rectangles = bad_rows,
                 .images = NULL };
    CHECK(extract_all(img, &bad));
    CHECK(!bad.images);

    free_image(img);
    return 0;
}

static int test_shrink_rectangles(void) {
    Rect row[1] = { { 10, 20, 8, 6 } };
    Rect *rows[1] = { row };
    Grid grid = { .width = 1, .height = 1, .rectangles = rows,
                  .images = NULL };

    CHECK(!shrink_rectangles(&grid, 1));
    CHECK(grid.rectangles[0][0].x == 11);
    CHECK(grid.rectangles[0][0].y == 21);
    CHECK(grid.rectangles[0][0].w == 6);
    CHECK(grid.rectangles[0][0].h == 4);

    // margin too big: fails and leaves the cell untouched
    CHECK(shrink_rectangles(&grid, 3));
    CHECK(grid.rectangles[0][0].x == 11);
    CHECK(grid.rectangles[0][0].w == 6);

    CHECK(shrink_rectangles(NULL, 1));
    return 0;
}

int main(void) {
    if (test_extract_letter()) return 1;
    if (test_letter_normalize_size()) return 1;
    if (test_extract_all()) return 1;
    if (test_shrink_rectangles()) return 1;

    printf(check_failures ? "Test crop FAILED\n" : "Test crop passed\n");
    return CHECK_SUMMARY();
}
