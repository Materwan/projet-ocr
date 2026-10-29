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
            if (!*get_array_elt(image,pos))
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
            if (!*get_array_elt(image,pos))
                count[x]++;
        }
    }
    return count;
}

size_t detect_line_column(size_t * sum,
    size_t size,
    size_t * grid,
    double mini)
{
    if (!sum || !grid || !size) return 0;
    size_t count = 0;
    for (size_t x = 0; x < size; x++)
    {
        if (mini<=*(sum+x))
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
            if (*(distance+x)>=margin)
            {
                if (*(distance+x)-margin<=*(distance+y)&&
                    *(distance+x)+margin>=*(distance+y))
                    occ[x]++;
            }
            else if (*(distance+x)+margin>=*(distance+y))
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
    if (!grid || !distance || index>size) return size;
    if (index && index < size-1)
        *(distance+index-1) = *(distance+index-1)+*(distance+index);
    for (size_t i = index; i < size-2; i++)
        *(distance+i) = *(distance+i+1);
    for (size_t i = index; i < size-1; i++)
        *(grid+i) = *(grid+i+1);
    return size - 1;
}

size_t all_equal(size_t * distance, size_t size, size_t elt, size_t margin)
{
    if (!distance || size <= 1) return size + 1;
    size_t count = 0;
    size_t mini = 0;
    if (elt>=margin)
        mini = elt-margin;
    while (count < size && 
        *(distance+count) >= mini &&
        *(distance+count) <= elt+margin)
        count++;
    if (count >= size-1)
        return count + 1;
    if (!count&&*(distance+count)+*(distance+count-1) <= elt+margin)
        return count-1;
    return count;
}

size_t clean(size_t * grid, size_t size, size_t margin)
{
    if (!grid || !size) return 0;
    size = regroup(grid, size);
    size_t * distance = get_distance(grid,size);
    for (size_t k = 0; k < size-1; k++)
        printf("%ld,",distance[k]);
    printf("\n");
    if (!distance) return size;
    size_t elt = occurence(distance, size-1, margin);
    printf("%ld\n",elt);
    size_t index = all_equal(distance, size-1, elt, margin);
    size_t save;
    while (index < size)
    {
        printf("%ld\n",index);
        save = delete_in_grid(grid,size,distance,index+1);
        if (save == size) {free(distance); return 0;}
        size = save;
        for (size_t k = 0; k < size-1; k++)
            printf("%ld,",distance[k]);
        printf("\n");
        elt = occurence(distance, size-1, margin);
        printf("%ld\n",elt);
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
    if (!image || percent < 0.0 || percent > 1.0) return 0;
    size_t * line = get_number_black_pixel_per_line(image);
    if (!line) return 0;

    size_t size_l = detect_line_column(line,
        image->shape[1],
        grid_l,
        percent*image->shape[0]);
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
    if (!image) return 0;
    size_t * column = get_number_black_pixel_per_column(image);
    if (!column) return 0;

    size_t size_c = detect_line_column(column,
        image->shape[0],
        grid_c,
        percent*image->shape[1]);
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

    double percent = 0.75;
    size_t margin = 50;

    size_t size_l = get_clean_line(image, grid_l, percent, margin);
    if (size_l < 2) {free(grid_l); free(grid_c); return NULL;}
    size_t size_c = get_clean_column(image, grid_c, percent, margin);
    if (size_c < 2) {free(grid_l); free(grid_c); return NULL;}

    Rect ** all_rect = malloc(sizeof(Rect *)*(size_l-1));
    if (!all_rect)  {free(grid_l); free(grid_c); return NULL;}

    for (size_t x = 0; x < size_l-1; x++)
    {
        all_rect[x] = malloc(sizeof(Rect)*(size_c-1));

        if (!all_rect[x])
            {
            free(grid_l);
            free(grid_c);
            for (size_t k = 0; k < x; k++)
                free(all_rect[k]);
            free(all_rect);
            return NULL;
            }

        for (size_t y = 0; y < size_c-1; y++)
        {
            all_rect[x][y].x = grid_c[y]+1;
            all_rect[x][y].y = grid_l[x]+1;
            all_rect[x][y].w = grid_c[y+1] - grid_c[y]-1;
            all_rect[x][y].h = grid_l[x+1] - grid_l[x]-1;
        }
    }

    free(grid_l);
    free(grid_c);

    Grid *grid = malloc(sizeof(Grid));
    if (!grid)
    {
        for (size_t k = 0; k < size_l-1; k++)
            free(all_rect[k]);
        free(all_rect);
        return NULL;
    }
    grid->width = size_c - 1;
    grid->height = size_l - 1;
    grid->rectangles = all_rect;
    grid->images = NULL;
    return grid;
}