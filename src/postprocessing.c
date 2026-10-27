#include "../include/postprocessing.h"
#include <math.h>

double filter(array* image, array* kernel, size_t x, size_t y)
{
    size_t *pos = malloc(2*sizeof(size_t));
    size_t *poskern = malloc(2*sizeof(size_t));
    double solution = 0;
    double *value;
    for (size_t xbis = 0;xbis<kernel->shape[0];xbis++)
    {
        pos[0] = xbis+x;
        poskern[0]  = xbis;
        for (size_t ybis = 0;ybis<kernel->shape[1];ybis++)
        {
            pos[1] = ybis+y;
            poskern[1]  = ybis;
            value = get_array_elt(image,pos);
            if (value)
                solution +=  *(value)*(*get_array_elt(kernel,poskern));
        }
    }
    free(poskern);
    free(pos);
    return solution;
}

array* convolution(array* image,array* kernel, size_t strip)
{
    if (!image || !kernel || image->dimension != 2 || !strip)
        return NULL;
    size_t new_wid = (image->shape[0] - kernel->shape[0]) / strip + 1;
    size_t new_hei = (image->shape[1] - kernel->shape[1]) / strip + 1;
    size_t *shape = malloc(sizeof(size_t)*2);
    shape[0] = new_wid;
    shape[1] = new_hei;
    array* new_array = create_array(shape,2);
    if (!new_array)
        return NULL;
    size_t pos[2];
    for (size_t x = 0; x < new_wid; x++)
    {
        pos[0] = x;
        for (size_t y = 0; y < new_hei; y++)
        {
            pos[1] = y;
            *get_array_elt(new_array, pos) =
                filter(image, kernel, x * strip, y * strip);
        }
    }
    return new_array;
}