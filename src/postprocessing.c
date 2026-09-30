#include <stdio.h>
#include <stdlib.h>

//test
//hint: Convolution = détecter les structures locales.
//Hough = regrouper ces structures pour trouver des droites

/*
 *
 *      Function <name function>
 *
 *      Description: <describe>
 * 
 *      Arguments:
 *          <type>: <meaning>
 *          
 *      Return:
 *          <value return>: <meaning>
 * 
 */

struct gray_image {
    int width;
    int height;
    char mnumber[2];
    int *matrix;
};

int get_from_image(struct gray_image* image,int x,int y);
int filter(struct gray_image* image,struct matrix* kernel,int x,int y);
int* convolution(struct gray_image* image,struct matrix* kernel);
void free_all(struct gray_image* image,struct matrix* kernel,int *new_array);

/*
 *
 *      Function get_from_image
 *
 *      Description: get the value in a image by a x and y
 * 
 *      Arguments:
 *          struct gray_image* image: a image
 *          int x: a horizontal position of a pixel
 *          int y: a vertical position of a pixel
 *          
 *      Return:
 *          0: the pixel is located outside the image
 *          int: the value of the pixel in the position (x,y)
 * 
 */

int get_from_image(struct gray_image* image,int x,int y)
{
    if (x>=image->height||y>=image->width||x<0||y<0)
        return 0;
    return image->matrix[x*image->width+y];
}

/*
 *
 *      Function filter
 *
 *      Description: calculate the sum of matrix_image(i,j)*matrix_kernel(i,j)
 * 
 *      Arguments:
 *          struct gray_image* image: a image
 *          struct matrix* kernel: a 3*3 matrix
 *          int x: a horizontal position of a pixel
 *          int y: a vertical position of a pixel
 *          
 *      Return:
 *          int: the sum of matrix_image(i,j)*matrix_kernel(i,j) with (x,y) 
 *               the position of the pixel in the center of the kernel
 * 
 */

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

/*
 *
 *      Function convolution
 *
 *      Description: make the matrix of convolution of a image
 * 
 *      Arguments:
 *          struct gray_image* image: a image
 *          struct matrix* kernel: a 3*3 matrix
 *          
 *      Return:
 *          NULL: error
 *          int*: the matrix of convolution 
 * 
 */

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
    for (int x = kernel->height/2;x<=image->height;x+=kernel->strip)
    {
        for (int y = kernel->width/2;y<=image->width;y+=kernel->strip)
        {
            *(new_array+index) = filter(image,kernel,x,y);
            index++;
        }
    }
    return new_array;
}

/*
 *
 *      Function free_all
 *
 *      Description: free all malloc value
 * 
 *      Arguments:
 *          struct gray_image* image: a image
 *          struct matrix* kernel: a 3*3 matrix
 *          int *new_array: a matrix of convolution
 * 
 */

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