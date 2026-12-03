#include <processing/crop.h>

Image *extract_letter(const Image *image, Rect cell) {
    if (!image || !image->binary_pixels) return NULL;
    if (cell.w == 0 || cell.h == 0) return NULL;
    if (cell.x + cell.w > image->width
        || cell.y + cell.h > image->height) return NULL;

    // calloc: filename and the unused pixel buffers are NULL
    Image *res = calloc(1, sizeof(Image));
    if (!res) return NULL;
    res->width = cell.w;
    res->height = cell.h;

    res->binary_pixels = malloc(sizeof(BinaryPixel) * cell.w * cell.h);
    if (!res->binary_pixels) {
        free(res);
        return NULL;
    }

    // pixels are stored row by row: index = y * width + x
    for (size_t y = 0; y < cell.h; y++) {
        for (size_t x = 0; x < cell.w; x++) {
            res->binary_pixels[y * cell.w + x] =
                image->binary_pixels[(y + cell.y) *
                    image->width + (x + cell.x)];
        }
    }

    return res;
}


Image *letter_normalize_size(const Image *image) {
    if (!image || !image->binary_pixels) return NULL;
    if (image->width == 0 || image->height == 0) return NULL;

    Image *res = calloc(1, sizeof(Image));
    if (!res) return NULL;
    res->width = LETTER_SIZE;
    res->height = LETTER_SIZE;

    res->binary_pixels = malloc(sizeof(BinaryPixel) *
        LETTER_SIZE * LETTER_SIZE);
    if (!res->binary_pixels) {
        free(res);
        return NULL;
    }

    for (size_t y = 0; y < LETTER_SIZE; y++) {
        // integer maths: exact bounds, y0 < height and y1 <= height
        size_t y0 = y * image->height / LETTER_SIZE;
        size_t y1 = (y + 1) * image->height / LETTER_SIZE;
        if (y1 <= y0) y1 = y0 + 1;
        for (size_t x = 0; x < LETTER_SIZE; x++) {
            size_t x0 = x * image->width / LETTER_SIZE;
            size_t x1 = (x + 1) * image->width / LETTER_SIZE;
            if (x1 <= x0) x1 = x0 + 1;

            size_t black = 0, total = 0;
            for (size_t sy = y0; sy < y1; sy++)
                for (size_t sx = x0; sx < x1; sx++) {
                    black += image->binary_pixels[sy *
                        image->width + sx].black;
                    total++;
                }
            res->binary_pixels[y * LETTER_SIZE + x].black =
                (2 * black >= total);
        }
    }
    return res;
}


// Free grid->images, also when it is only partially filled
// (unset entries are zeroed)
static void free_grid_images(Grid *grid) {
    for (size_t row = 0; row < grid->height; row++) {
        if (!grid->images[row]) continue;
        for (size_t col = 0; col < grid->width; col++)
            free(grid->images[row][col].binary_pixels);
        free(grid->images[row]);
    }
    free(grid->images);
    grid->images = NULL;
}


int extract_all(const Image *image, Grid *grid) {
    if (!image || !grid) return 1;
    if (!image->binary_pixels || !grid->rectangles) return 1;

    // images[row][col], same layout as rectangles[row][col]
    grid->images = calloc(grid->height, sizeof(Image *));
    if (!grid->images) return 1;

    for (size_t row = 0; row < grid->height; row++) {
        grid->images[row] = calloc(grid->width, sizeof(Image));
        if (!grid->images[row]) {
            free_grid_images(grid);
            return 1;
        }

        for (size_t col = 0; col < grid->width; col++) {
            Image *letter = extract_letter(image, grid->rectangles[row][col]);
            if (!letter) {
                free_grid_images(grid);
                return 1;
            }
            // move the pixels into the grid, only the struct itself is freed
            grid->images[row][col] = *letter;
            free(letter);
        }
    }

    return 0;
}


int shrink_rectangles(Grid *grid, size_t margin) {
    if (!grid || !grid->rectangles) return 1;

    // check every cell first, the grid is left untouched on failure
    for (size_t row = 0; row < grid->height; row++) {
        for (size_t col = 0; col < grid->width; col++) {
            Rect cell = grid->rectangles[row][col];
            if (cell.w <= 2 * margin || cell.h <= 2 * margin) return 1;
        }
    }

    for (size_t row = 0; row < grid->height; row++) {
        for (size_t col = 0; col < grid->width; col++) {
            Rect *cell = &grid->rectangles[row][col];
            cell->x += margin;
            cell->y += margin;
            cell->w -= 2 * margin;
            cell->h -= 2 * margin;
        }
    }

    return 0;
}
