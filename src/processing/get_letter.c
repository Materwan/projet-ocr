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
            Letter *grown = count == capacity
                ? realloc(letters, sizeof(Letter) * capacity * 2)
                : letters;
            if (!nb_black || !grown)
            {
                free(rect);
                free_letters(letters, count);
                free(pixels);
                return NULL;
            }
            if (grown != letters) capacity *= 2;
            letters = grown;
            letters[count].size = nb_black;
            letters[count].rectangle = rect;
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

// Debris (noise, pieces of the grid lines) is too short, too flat or too
// thin to be a letter
static int is_letter_shaped(const Rect *rect)
{
    return rect->h >= MIN_LETTER_HEIGHT
        && rect->w <= 2 * rect->h
        && rect->h <= 8 * rect->w;
}

void filter_by_height(Letter **letters, size_t *size)
{
    if (!letters || !*letters || !size || !(*size)) return;

    // Remove the debris first: it would otherwise skew the median
    size_t count = 0;
    for (size_t i = 0; i < *size; i++)
    {
        if (is_letter_shaped((*letters)[i].rectangle))
            (*letters)[count++] = (*letters)[i];
        else
            free((*letters)[i].rectangle);
    }
    *size = count;
    if (!count)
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

void free_letters(Letter *letter, size_t size)
{
    if (!letter || !size) return;
    for (size_t i = 0; i < size; i++)
        free(letter[i].rectangle);
    free(letter);
}
