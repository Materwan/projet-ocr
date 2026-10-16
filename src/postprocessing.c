#include "../include/postprocessing.h"
#include <math.h>

double filter(array* image, array* kernel, size_t x, size_t y)
{
    size_t *pos = malloc(2*sizeof(size_t));
    size_t *poskern = malloc(2*sizeof(size_t));
    double solution = 0;
    double value = 0;
    for (size_t xbis = 0;xbis<kernel->shape[0];xbis++)
    {
        pos[0] = xbis+x;
        poskern[0]  = xbis;
        for (size_t ybis = 0;ybis<kernel->shape[1];ybis++)
        {
            pos[1] = ybis+y;
            poskern[1]  = ybis;
            value = *get_array_elt(image, size_t *pos);
            solution +=  value*(*get_array_elt(kernel, size_t *poskenr));
        }
    }
    free(poskern);
    free(pos);
    return solution;
}

array* convolution(array* image,array* kernel, size_t strip)
{
    if (!image || !kernel || image->dimension != 2)
        return NULL;
    size_t new_wid = floor((image->shape[0]+2*(image->shape[0]-1)
                    -kernel->shape[0]-1)/strip+1);
    size_t new_hei = floor((image->shape[1]+2*(image->shape[1]-1)
                    -kernel->shape[1]-1)/strip+1);
    size_t shape = malloc(sizeof(size_t)*2);
    shape[0] = new_wid;
    shape[1] = new_hei;
    array* new_array = create_array(shape,2);
    if (!new_array)
        return NULL;
    size_t index = 0;
    for (size_t x = 0;x<image->shape[0];x+=strip)
    {
        for (size_t y = 0;y<image->shape[1];y+=strip)
        {
            new_array->value[index] = filter(image,kernel,x,y);
            index++;
        }
    }
    return new_array;
}