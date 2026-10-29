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
        {
            pos[0] = y;
            if (*get_array_elt(image,pos))
                *(count+x)++;
        }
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
        {
            pos[1] = y;
            if (*get_array_elt(image,pos))
                *(count+x)++;
        }
    }
    return count;
}

size_t detect_line_column(size_t * sum,
    size_t size,
    size_t * grid,
    double percent)
{
    if (!sum || !grid || !size || 0.0 >= percent || percent >= 1.0) return 0;
    size_t count = 0;
    for (size_t x = 0; x < size; x++)
    {
        if (percent*size<=*(sum+x))
        {
            *(grid+count) = x;
            count++;
        }
    }
    return count;
}

size_t regroup(size_t * grid, size_t size)
{
    if (!grid || !size) return 0;
    size_t count = 0;
    for (size_t x = 1; x < size; x++)
    {
        if (*(grid+count)+1 == *(grid+x))
            *(grid+count) = *(grid+x);
        else
        {
            count++;
            *(grid+count) = *(grid+x);
        }
    }
    return count + 1;
}

size_t * get_distance(size_t * grid, size_t size)
{
    if (!grid || size < 2) return NULL;
    size_t * distance = malloc((size-1)*sizeof(size_t));
    if (!distance) return NULL;
    for (size_t x = 0; x < size-1; x++)
        *(distance+x) = *(grid+x+1)-*(grid+x);
    return distance;
}

size_t occurence(size_t * distance, size_t size, size_t margin)
{
    if (!distance || !size) return 0;
    size_t * occ = realloc(distance,size*sizeof(size_t));
    if (!occ) return 0;
    size_t count;
    for (size_t x = 0; x < size; x++)
    {
        count = 0;
        for (size_t y = x; y < size; y++)
        {
            if (*(occ+x)-margin<=*(occ+y)&&*(occ+x)+margin>=*(occ+y))
                count++;
        }
    *(occ+x) = count;
    }
    size_t maxi = 0;
    for (size_t x = 1; x < size; x++)
    {
        if (*(occ+maxi)<*(occ+x))
            maxi = x;
    }
    free(occ);
    return *(distance+maxi);
}

size_t delete_in_grid(size_t * grid,
    size_t size,
    size_t * distance,
    size_t index)
{
    if (!grid || !distance || index>=size) return size;
    if (index&&index<size-1)
        *(distance+index) = *(distance+index-1)+*(distance+index+1);
    size_t i = index + 1;
    while (i<size-2)
    {
        *(distance+i) = *(distance+i+1);
        i++;
    }
    i = index;
    while (i<size-1)
    {
        *(grid+i) = *(grid+i+1);
        i++;
    }
    return size - 1;
}

size_t all_equal(size_t * distance, size_t size, size_t elt, size_t margin)
{
    if (!distance) return size;
    size_t count = 0;
    while (count < size && 
        *(distance+count) >= elt-margin &&
        *(distance+count) <= elt+margin)
        count++;
    return count;
}

size_t clean(size_t * grid, size_t size, size_t margin)
{
    if (!grid || !size) return 0;
    size_t * distance = get_distance(grid,size);
    if (!distance) return size;
    size_t elt = occurence(distance, size-1, margin);
    size_t index = all_equal(distance, size-1, elt, margin);
    while (index != size-1)
    {
        size = delete_in_grid(grid,size,distance,index+1);
        elt = occurence(distance, size-1, margin);
        index = all_equal(distance, size-1, elt, margin);
    }
    free(distance);
    return count + 1;
}

Grid *get_grid(array *image)
{
    (void)image;

    return NULL;
}