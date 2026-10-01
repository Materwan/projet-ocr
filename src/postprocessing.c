#include "../include/postprocessing.h"

int get_from_image(struct gray_image* image,int x,int y)
{
    if (x>=image->height||y>=image->width||x<0||y<0)
        return 0;
    return image->matrix[x*image->width+y];
}

int filter(struct gray_image* image,struct matrix* kernel,int x,int y)
{
    int solution = 0;
    int xbis = 0;
    int ybis = 0;
    int value = 0;
    for (int index = 0;index<9;index++)
    {
        xbis = x-1+index/3;
        ybis = y-1+index%3;
        value = get_from_image(image,xbis,ybis);
        solution +=  value*kernel->matrix[index];
    }
    return solution;
}

int* convolution(struct gray_image* image,struct matrix* kernel)
{
    if (!image || !kernel)
        return NULL;
    int size_image = image->width*image->height;
    int size_kernel = kernel->width*kernel->height;
    size_t len = sizeof(int)*(((size_image-size_kernel)/2)/kernel->strip);
    int* new_array = malloc(len);
    if (!new_array)
        return NULL;
    int index = 0;
    for (int x = kernel->height/2;x<image->height;x+=kernel->strip)
    {
        for (int y = kernel->width/2;y<image->width;y+=kernel->strip)
        {
            *(new_array+index) = filter(image,kernel,x,y);
            index++;
        }
    }
    return new_array;
}

void free_all(struct gray_image* image,struct matrix* kernel,int *new_array)
{
    if (new_array)
        free(new_array);
    if (image)
    {
        if (image->matrix)
            free(image->matrix);
        free(image);    
    }
    if (kernel)
    {
        if (kernel->matrix)
            free(kernel->matrix);
        free(kernel);
    }
}