#include "../include/get_grid.h"

size_t * get_number_black_pixel_per_line(array * image)
{
    if (!image || image->dimension != 2) return NULL;
    size_t * count = calloc(image->shape[1],sizeof(size_t));
    if (!count) return NULL;
    pos[2];
    for (size_t x = 0;x<image->shape[1];x++)
    {
        pos[1] = x;
        for (size_t y = 0;y<image->shape[0];y++)
            pos[0] = y;
            if (*get_array_elt(image,pos))
                *(count+x)++;
    }
    return count;
}

size_t * get_number_black_pixel_per_column(array * image)
{
    if (!image || image->dimension != 2) return NULL;
    size_t * count = calloc(image->shape[0],sizeof(size_t));
    if (!count) return NULL;
    pos[2];
    for (size_t x = 0;x<image->shape[0];x++)
    {
        pos[0] = x;
        for (size_t y = 0;y<image->shape[1];y++)
            pos[1] = y;
            if (*get_array_elt(image,pos))
                *(count+x)++;
    }
    return count;
}

size_t * occurence_approx(size_t * sum, size_t size, size_t approx)
{
    if (!sum) return NULL;
    size_t * occ = realloc(sum,size*sizeof(size_t));
    if (!occ) return NULL;
    size_t count;
    for (size_t x = 0; x < size; x++)
    {
        count = 0;
        for (size_t y = x; y < size; y++)
        {
            if (*(occ+x)-approx<=*(occ+y)&&*(occ+x)+approx>=*(occ+y))
                count++;
        }
    *(occ+x) = count;
    }
    return occ;
}

Grid *get_grid(array *image) {
    (void)image;

    return NULL;
}