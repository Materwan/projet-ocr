#ifndef ARRAY_H
#define ARRAY_H

#include <stdlib.h>
#include <stdio.h>
#include <string.h>

#define MAX_DIMENSION_PRINT 6  // even number please
#define PRINT_DIGIT 5          // number of caracter to display
                               // (include '-' sign)

// Array are used to store N dimensions elements, for example
// the dataset (images to train the model) are
// a list of images (matrix) so a 3D structure
// shape : (n_images, images_width, images_height)
typedef struct {
    double *values;
    size_t *shape; // The width, height, depth... (Allocated)
    size_t size; // The number of values (product of all shapes)
    size_t dimension; // The number of dimensions of the matrix
} array;


typedef double(* array_mapping_function)(double);


/*
 *
 *      Function create_array
 *
 *      Description: Allocate memory for an array
 * 
 *      Arguments:
 *          shape: all the dimensions sizes
 *          dimension: number of dimensions
 * 
 *      Return:
 *          array: if success
 *          NULL: if fail
 * 
 */
array *create_array(size_t *shape, size_t dimension);

/*
 *
 *      Function free_array
 *
 *      Description: Free an array
 * 
 */
void free_array(array *a);

/*
 *
 *      Function get_array_elt
 *
 *      Description: Get the pointer to the x column, y row
 * 
 *      Arguments:
 *          matrix: the matrix from which to get the pointer
 *          pos: the position in each dimension
 * 
 *      Return:
 *          float: if success
 *          NULL: if fail
 * 
 */
double *get_array_elt(array *a, size_t *pos);

/*
 *
 *      Function print_array
 *
 *      Description: Display the elements of the array
 * 
 *      Arguments:
 *          array: the array to print
 * 
 * 
 */
void print_array(array *a);

/*
 *
 *      Function array_mul_scal
 *
 *      Description: Create a array resulting
 *                   of the scalar multiplication of an array
 * 
 *      Arguments:
 *          a: the matrix
 *          scalar: the scalar
 * 
 *      Return:
 *          matrix: if success
 *          NULL: if fail
 * 
 */
array *array_mul_scal(array *a, double scalar);

/*
 *
 *      Function array_fill
 *
 *      Description: Create a array resulting full of `value`
 * 
 *      Arguments:
 *          shape: the shape of the final array
 *          dimension: the number of dimensions of the array
 *          value: the value to fill with
 * 
 *      Return:
 *          array: if success
 *          NULL: if fail
 * 
 */
array *array_fill(size_t *shape, size_t dimension, double value);

/*
 *
 *      Function identity
 *
 *      Description: Create an identity array of size * dimension
 * 
 *      Arguments:
 *          size: the size of each dimension
 *          dimension: the number of dimension
 * 
 *      Return:
 *          array: if success
 *          NULL: if fail
 * 
 */
array *identity_array(size_t size, size_t dimension);

/*
 *
 *      Function arange
 *
 *      Description: Create an araay with values from 1 to n
 * 
 *      Arguments:
 *          shape: the size of each dimension
 *          dimension: the number of dimension
 * 
 *      Return:
 *          array: if success
 *          NULL: if fail
 * 
 */
array *arange_array(size_t *shape, size_t dimension);

/*
 *
 *      Function copy_shape
 *
 *      Description: Create an allocated copy of a shape
 * 
 *      Arguments:
 *          shape: the size of each dimension
 *          dimension: the number of dimension
 * 
 *      Return:
 *          size_t: if success
 *          NULL: if fail
 * 
 */
size_t *copy_shape(size_t *shape, size_t dim);

/*
 *
 *      Function array_map
 *
 *      Description: Apply a function to all value of an array
 *                   do not create a new array
 * 
 *      Arguments:
 *          a: the array
 *          height: the number of rows
 * 
 */
void array_map(array *a, array_mapping_function func);

#endif
