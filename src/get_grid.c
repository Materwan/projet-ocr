#include "../include/get_grid.h"

size_t * get_number_black_pixel_per_line(array * image)
{
    if (!image || image->dimension != 2) return NULL;
    size_t * count = calloc(image->shape[1],sizeof(size_t));
    if (!count) return NULL;
    size_t pos[2];
    for (size_t x = 0;x<image->shape[1];x++)
    {
        pos[1] = x;
        for (size_t y = 0;y<image->shape[0];y++)
        {
            pos[0] = y;
            if (*get_array_elt(image,pos))
                count[x]++;
        }
    }
    return count;
}

size_t * get_number_black_pixel_per_column(array * image)
{
    if (!image || image->dimension != 2) return NULL;
    size_t * count = calloc(image->shape[0],sizeof(size_t));
    if (!count) return NULL;
    size_t pos[2];
    for (size_t x = 0;x<image->shape[0];x++)
    {
        pos[0] = x;
        for (size_t y = 0;y<image->shape[1];y++)
        {
            pos[1] = y;
            if (*get_array_elt(image,pos))
                count[x]++;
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
    size_t * occ = calloc(size,sizeof(size_t));
    if (!occ) return 0;
    for (size_t x = 0; x < size; x++)
    {
        for (size_t y = x; y < size; y++)
        {
            if (*(distance+x)-margin<=*(distance+y)&&
                *(distance+x)+margin>=*(distance+y))
                occ[x]++;
        }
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
    if (index && index < size-1)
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
    if (!distance) return size + 1;
    size_t count = 0;
    while (count < size && 
        *(distance+count) >= elt-margin &&
        *(distance+count) <= elt+margin)
        count++;
    if (count == size)
        return size + 1;
    if (count == size-1)
        return size;
    if (*(distance+count+1) >= elt-margin &&
        *(distance+count+1) <= elt+margin)
        return count;
    return count + 1;
}

size_t clean(size_t * grid, size_t size, size_t margin)
{
    if (!grid || !size) return 0;
    size = regroup(grid, size);
    size_t * distance = get_distance(grid,size);
    if (!distance) return size;
    size_t elt = occurence(distance, size-1, margin);
    size_t index = all_equal(distance, size-1, elt, margin);
    while (index != size)
    {
        size = delete_in_grid(grid,size,distance,index+1);
        elt = occurence(distance, size-1, margin);
        index = all_equal(distance, size-1, elt, margin);
    }
    free(distance);
    return size;
}

size_t get_clean_line(array * image,
    size_t * grid_l,
    double percent,
    size_t margin)
{
    if (!image) return 0;
    size_t * line = get_number_black_pixel_per_line(image);
    if (!line) return 0;

    size_t size_l = detect_line_column(line, image->shape[1], grid_l, percent);
    free(line);
    if (!size_l) return 0;

    size_l = regroup(grid_l, size_l);
    size_l = clean(grid_l, size_l, margin);
    return size_l;
}

size_t get_clean_column(array * image,
    size_t * grid_c,
    double percent,
    size_t margin)
{
    if (!image) return NULL;
    size_t * column = get_number_black_pixel_per_column(image);
    if (!column) return NULL;

    size_t size_c = detect_line_column(column, image->shape[0], grid_c, percent);
    free(column);
    if (!size_c) return 0;

    size_c = regroup(grid_c, size_c);
    size_c = clean(grid_c, size_c, margin);
    return size_c;
}

Grid *get_grid(array *image)
{
    if (!image) return NULL;
    size_t * grid_l = malloc(image->shape[1]*sizeof(size_t));
    if (!grid_l) return NULL;
    size_t * grid_c = malloc(image->shape[0]*sizeof(size_t));
    if (!grid_c) {free(grid_l); return NULL;}

    double percent = 0.75:
    size_t margin = 50;

    size_t size_l = get_clean_line(image, grid_l, percent, margin);
    if (!size_l) {free(grid_l); free(grid_c); return NULL;}
    size_t size_c = get_clean_column(image, grid_c, percent, margin);
    if (!size_c) {free(grid_l); free(grid_c); return NULL;}


}