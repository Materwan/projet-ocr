#include <processing/crop.h>
#include "check.h"

int test_extract_letter(char *filename) {

    Image *image = load_image(filename);
    CHECK(image);
    if (!image) return 1;

    CHECK(!image_to_gray(image));
    CHECK(!gray_image_to_binary(image));

    Rect rect_fail = { .x = 1000, .y = 1000, .w = 1000, .h = 1000};
    Image *extract_fail = extract_letter(image, rect_fail);
    CHECK(!extract_fail);

    Rect rect_success = { .x = 200, .y = 100, .w = 300, .h = 100};
    Image *extract_success = extract_letter(image, rect_success);
    CHECK(extract_success);
    if (!extract_success) return 1;
    CHECK(extract_success->width == 300);
    CHECK(extract_success->height == 100);
    CHECK(extract_success->binary_pixels);

    free_image(image);
    free_image(extract_success);

    return 0;

}


int test_letter_normalize(char *filename) {

    char resize_path[] = "resize.png";

    Image *image = load_image(filename);
    CHECK(image);
    if (!image) return 1;

    CHECK(!image_to_gray(image));
    CHECK(!gray_image_to_binary(image));

    Rect rect = { .x = 200, .y = 100, .w = 300, .h = 100};
    Image *extract = extract_letter(image, rect);

    Image *resize_success = letter_normalize_size(extract);
    CHECK(resize_success);
    if (!resize_success) return 1;
    CHECK(resize_success->binary_pixels);

    CHECK(!save_image(resize_success, resize_path, BINARY));
    printf("Resized image saved at %s\n", resize_path);

    free_image(image);
    free_image(extract);
    free_image(resize_success);

    return 0;

}


int test_extract_all(char *filename) {

    Image *image = load_image(filename);
    CHECK(image);
    if (!image) return 1;

    CHECK(!image_to_gray(image));
    CHECK(!gray_image_to_binary(image));

    array *image_array = binary_image_to_array(image);

    Grid *grid = get_grid(image_array);

    printf("%ld, %ld\n", grid->width, grid->height);

    CHECK(!extract_all(image, grid));
    CHECK(grid->images);

    free_array(image_array);
    free_image(image);
    for (size_t row = 0; row < grid->height; row++) {
        for (size_t col = 0; col < grid->width; col++)
            free(grid->images[row][col].binary_pixels);
        free(grid->images[row]);
        free(grid->rectangles[row]);
    }
    free(grid->images);
    free(grid->rectangles);
    free(grid);

    return 0;

}


int main(int argc, char *argv[]) {

    char *filename;
    if (argc != 2) {
        filename = "images/level_1_image_1.png";
    } else filename = argv[1];

    if (test_extract_letter(filename)) return 1;
    if (test_letter_normalize(filename)) return 1;
    if (test_extract_all(filename)) return 1;

    printf(check_failures ? "Test crop FAILED\n" : "Test crop passed\n");

    return CHECK_SUMMARY();
}