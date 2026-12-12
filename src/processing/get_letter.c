#include <processing/get_letter.h>

// Bounds of a component, in image coordinates (rows and columns)
typedef struct { size_t row0, col0, row1, col1; } Bounds;

// Erase the component of black pixels that contains (row, col) and grow
// bounds to fit it. Returns the number of pixels erased
static size_t flood_fill(BinaryPixel *pixels,
    size_t row,
    size_t col,
    size_t height,
    size_t width,
    Bounds *bounds)
{
    // A neighbour above row 0 or left of column 0 wraps around to a huge
    // value, so this test rejects it too
    if (row >= height || col >= width || !pixels[width * row + col].black)
        return 0;

    pixels[width * row + col].black = 0;
    if (row < bounds->row0) bounds->row0 = row;
    if (row > bounds->row1) bounds->row1 = row;
    if (col < bounds->col0) bounds->col0 = col;
    if (col > bounds->col1) bounds->col1 = col;

    size_t size = 1;
    for (int d_row = -1; d_row <= 1; d_row++)
        for (int d_col = -1; d_col <= 1; d_col++)
            if (d_row || d_col)
                size += flood_fill(pixels,
                    row + d_row,
                    col + d_col,
                    height,
                    width,
                    bounds);
    return size;
}

size_t component_bounding_box(BinaryPixel *pixels,
    size_t row,
    size_t col,
    size_t height,
    size_t width,
    Rect **rect)
{
    *rect = NULL;
    Bounds bounds = { row, col, row, col };
    size_t size = flood_fill(pixels, row, col, height, width, &bounds);
    if (!size) return 0;

    *rect = malloc(sizeof(Rect));
    if (!*rect) return 0;

    (*rect)->x = bounds.col0;
    (*rect)->y = bounds.row0;
    (*rect)->w = bounds.col1 - bounds.col0 + 1;
    (*rect)->h = bounds.row1 - bounds.row0 + 1;
    return size;
}

// Mean gray of the black pixels of rect, 0 if the image has no gray pixels
static unsigned char mean_gray(const Image *image, const Rect *rect)
{
    if (!image->gray_pixels) return 0;

    size_t sum = 0;
    size_t count = 0;
    for (size_t row = rect->y; row < rect->y + rect->h; row++)
    {
        for (size_t col = rect->x; col < rect->x + rect->w; col++)
        {
            size_t i = image->width * row + col;
            if (!image->binary_pixels[i].black) continue;
            sum += image->gray_pixels[i].gray;
            count++;
        }
    }
    return count ? sum / count : 0;
}

Letter *find_letters(Image *image, size_t *size)
{
    if (!size || !image || !image->binary_pixels) return NULL;

    // Work on a copy: the components are erased while they are found
    size_t nb_pixels = image->height * image->width;
    BinaryPixel *pixels = malloc(sizeof(BinaryPixel) * nb_pixels);
    if (!pixels) return NULL;
    memcpy(pixels, image->binary_pixels, sizeof(BinaryPixel) * nb_pixels);

    size_t capacity = 16;
    size_t count = 0;
    Letter *letters = malloc(sizeof(Letter) * capacity);
    if (!letters)
    {
        free(pixels);
        return NULL;
    }

    for (size_t row = 0; row < image->height; row++)
    {
        for (size_t col = 0; col < image->width; col++)
        {
            if (!pixels[image->width * row + col].black) continue;

            // A new component: it is erased from pixels
            Rect *rect;
            size_t nb_black = component_bounding_box(pixels,
                row,
                col,
                image->height,
                image->width,
                &rect);
            if (nb_black && count == capacity)
            {
                // realloc may grow the array in place: the capacity follows
                // the allocation, not the address
                Letter *grown = realloc(letters,
                    sizeof(Letter) * capacity * 2);
                if (grown)
                {
                    letters = grown;
                    capacity *= 2;
                }
            }
            if (!nb_black || count == capacity)
            {
                free(rect);
                free_letters(letters, count);
                free(pixels);
                return NULL;
            }
            letters[count].size = nb_black;
            letters[count].rectangle = rect;
            letters[count].gray = mean_gray(image, rect);
            count++;
        }
    }

    free(pixels);
    *size = count;
    if (!count) {free(letters); return NULL;}
    return letters;
}

static int compare_height(const void *a, const void *b)
{
    const Letter *letter_a = a;
    const Letter *letter_b = b;

    if (letter_a->rectangle->h > letter_b->rectangle->h)
        return 1;
    if (letter_a->rectangle->h < letter_b->rectangle->h)
        return -1;
    return 0;
}

void sort_by_height(Letter *letters, size_t size)
{
    if (!letters || !size) return;

    qsort(letters, size, sizeof(Letter), compare_height);
}

// Debris (noise, pieces of the grid lines, frames of drawings) is too
// short, too flat, too thin or too hollow to be a letter. Letters that
// touch each other form one wide component, which is kept
static int is_letter_shaped(const Letter *letter)
{
    const Rect *rect = letter->rectangle;
    return rect->h >= MIN_LETTER_HEIGHT
        && rect->w <= 4 * rect->h
        && rect->h <= 8 * rect->w
        && 10 * letter->size >= rect->w * rect->h;
}

// Keep the letters accepted by keep, free the others
static void keep_letters(Letter *letters, size_t *size,
    int (*keep)(const Letter *, unsigned), unsigned limit)
{
    size_t count = 0;
    for (size_t i = 0; i < *size; i++)
    {
        if (keep(&letters[i], limit))
            letters[count++] = letters[i];
        else
            free(letters[i].rectangle);
    }
    *size = count;
}

static int keep_shape(const Letter *letter, unsigned limit)
{
    (void)limit;
    return is_letter_shaped(letter);
}

static int keep_dark(const Letter *letter, unsigned limit)
{
    return letter->gray <= limit;
}

// Highest gray of a letter: halfway between the median letter and white.
// Paper folds and faded lines are much lighter than the printed letters
static unsigned gray_limit(const Letter *letters, size_t size)
{
    size_t histogram[256] = { 0 };
    for (size_t i = 0; i < size; i++)
        histogram[letters[i].gray]++;

    unsigned median = 0;
    size_t below = histogram[0];
    while (median < 255 && below <= size / 2)
        below += histogram[++median];
    return (median + 255) / 2;
}

void filter_by_height(Letter **letters, size_t *size)
{
    if (!letters || !*letters || !size || !(*size)) return;

    // Remove the debris first: it would otherwise skew the medians
    keep_letters(*letters, size, keep_shape, 0);
    keep_letters(*letters, size, keep_dark, gray_limit(*letters, *size));
    if (!*size)
    {
        free(*letters);
        *letters = NULL;
        return;
    }

    sort_by_height(*letters, *size);

    // Range of the accepted heights around the median
    size_t median = (*letters)[*size / 2].rectangle->h;
    size_t mini = median * 2 / 3;
    size_t max = median * 3 / 2;

    size_t ind_min = 0;
    size_t ind_max = *size - 1;

    // Delete the letters whose height is too far from the median
    while ((*letters)[ind_min].rectangle->h < mini)
        ind_min++;

    while ((*letters)[ind_max].rectangle->h > max)
        ind_max--;

    size_t new_size = ind_max - ind_min + 1;

    for (size_t i = 0; i < ind_min; i++)
        free((*letters)[i].rectangle);

    for (size_t i = ind_max + 1; i < *size; i++)
        free((*letters)[i].rectangle);

    for (size_t i = 0; i < new_size; i++)
        (*letters)[i] = (*letters)[i + ind_min];

    // Resize the list of letters
    Letter *tmp = realloc(*letters, sizeof(Letter) * new_size);
    if (tmp) *letters = tmp;
    *size = new_size;
}

// Number of black pixels in the column x of rect
static size_t column_ink(const Image *image, const Rect *rect, size_t x)
{
    size_t ink = 0;
    for (size_t row = rect->y; row < rect->y + rect->h; row++)
        ink += image->binary_pixels[image->width * row + rect->x + x].black;
    return ink;
}

// Column (from the left of rect) where to cut a component made of several
// letters that touch each other, 0 if it is a single letter. Such letters
// are joined by a thin link (a serif, a bar), while every column of a wide
// letter such as M or W crosses a whole stroke
static size_t find_cut(const Image *image, const Rect *rect)
{
    // Only a component wider than 1.1 times its height is suspicious
    if (10 * rect->w <= 11 * rect->h) return 0;

    // Narrowest width of a piece
    size_t margin = rect->h * 35 / 100;
    if (margin < 2) margin = 2;

    size_t cut = 0;
    size_t best = rect->h / 5 + 1;  // a link is at most a fifth of the height
    for (size_t x = margin; x + margin < rect->w; x++)
    {
        size_t ink = column_ink(image, rect, x);
        if (ink < best)
        {
            best = ink;
            cut = x;
        }
    }
    return cut;
}

int split_touching_letters(const Image *image, Letter **letters, size_t *size)
{
    if (!image || !image->binary_pixels || !letters || !*letters || !size)
        return 0;

    // The right pieces are added at the end, so they are cut again if needed
    for (size_t i = 0; i < *size;)
    {
        size_t cut = find_cut(image, (*letters)[i].rectangle);
        if (!cut)
        {
            i++;
            continue;
        }

        Letter *grown = realloc(*letters, sizeof(Letter) * (*size + 1));
        if (!grown) return -1;
        *letters = grown;
        Rect *right = malloc(sizeof(Rect));
        if (!right) return -1;

        Rect *left = grown[i].rectangle;
        size_t left_size = 0;
        for (size_t x = 0; x < cut; x++)
            left_size += column_ink(image, left, x);

        *right = *left;
        right->x += cut;
        right->w -= cut;
        left->w = cut;

        grown[*size] = grown[i];
        grown[*size].rectangle = right;
        grown[*size].size -= left_size < grown[i].size
            ? left_size : grown[i].size;
        grown[i].size = left_size;
        (*size)++;
    }

    sort_by_height(*letters, *size);
    return 0;
}

void free_letters(Letter *letter, size_t size)
{
    if (!letter || !size) return;
    for (size_t i = 0; i < size; i++)
        free(letter[i].rectangle);
    free(letter);
}
