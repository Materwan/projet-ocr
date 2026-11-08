#ifndef MATRIX_H
#define MATRIX_H

#include <common/random.h>

#include <stdlib.h>
#include <stdio.h>
#include <string.h>

#define MAX_PRINT_ROWS 10       // even number please
#define MAX_PRINT_COLS 10       // even number please
#define PRINT_DIGIT 5           // number of caracter to display
                                // (include '-' sign)

/*
 * Intuition :
 * width = number of columns
 * height = number of lines
 * (x, y) xth column, yth line
 */


// Matrix are usually used for model weight
// that's why I create matrix_mul and not array_mul
// and why I created 2 different structures
typedef struct {
    double *values;
    size_t width, height;
} matrix;


typedef double(* matrix_mapping_function)(double);


/*
 *
 *      Function create_matrix
 *
 *      Description: Allocate memory for a matrix
 * 
 *      Arguments:
 *          width: the width of the matrix
 *          height: the height of the matrix
 * 
 *      Return:
 *          matrix: if success
 *          NULL: if fail
 * 
 */
matrix *create_matrix(size_t width, size_t height);

/*
 *
 *      Function free_matrix
 *
 *      Description: Free a matrix
 * 
 */
void free_matrix(matrix *m);

/*
 *
 *      Function get_matrix_elt
 *
 *      Description: Get the pointer to the x column, y row
 * 
 *      Arguments:
 *          matrix: the matrix from which to get the pointer
 *          x: the column
 *          y: the row
 * 
 *      Return:
 *          float: if success
 *          NULL: if fail
 * 
 */
double *get_matrix_elt(matrix *matrix, size_t x, size_t y);

/*
 *
 *      Function print_matrix
 *
 *      Description: Display the elements of the matrix
 * 
 *      Arguments:
 *          matrix: the matrix to print
 * 
 * 
 */
void print_matrix(matrix *m);

/*
 *
 *      Function matrix_add
 *
 *      Description: Create a matrix resulting of the addition of two other
 * 
 *      Arguments:
 *          m1: the first matrix
 *          m2: the second matrix
 * 
 *      Return:
 *          matrix: if success
 *          NULL: if fail
 * 
 */
matrix *matrix_add(matrix *m1, matrix *m2);

/*
 *
 *      Function matrix_mul
 *
 *      Description: Create a matrix resulting
 *                   of the multiplication of two other
 * 
 *      Arguments:
 *          m1: the first matrix
 *          m2: the second matrix
 * 
 *      Return:
 *          matrix: if success
 *          NULL: if fail
 * 
 */
matrix *matrix_mul(matrix *m1, matrix *m2);

/*
 *
 *      Function matrix_mul_scal
 *
 *      Description: Create a matrix resulting
 *                   of the scalar multiplication of a matrix
 * 
 *      Arguments:
 *          m1: the matrix
 *          scalar: the scalar
 * 
 *      Return:
 *          matrix: if success
 *          NULL: if fail
 * 
 */
matrix *matrix_mul_scal(matrix *m, double scalar);

/*
 *
 *      Function matrix_mul_scal
 *
 *      Description: Comapre two matrix (aij = bij)
 * 
 *      Arguments:
 *          m1: the first matrix
 *          m2: the second matrix
 * 
 *      Return:
 *          0: matrix are equal
 *          -1: error
 *          1: at least one value differ
 *          2: sizes different
 * 
 */
int matrix_compare(matrix *m1, matrix *m2);

/*
 *
 *      Function matrix_fill
 *
 *      Description: Create a matrix full of `value`
 * 
 *      Arguments:
 *          width: the number of columns
 *          height: the number of rows
 *          value: the value to fill with
 * 
 *      Return:
 *          matrix: if success
 *          NULL: if fail
 * 
 */
matrix *matrix_fill(size_t width, size_t height, double value);

/*
 *
 *      Function identity
 *
 *      Description: Create a identity matrix of width, height = size
 * 
 *      Arguments:
 *          size: the width, heigth of the matrix
 * 
 *      Return:
 *          matrix: if success
 *          NULL: if fail
 * 
 */
matrix *identity_matrix(size_t size);

/*
 *
 *      Function identity
 *
 *      Description: Create a matrix with values from 1 to n
 * 
 *      Arguments:
 *          width: the number of columns
 *          height: the number of rows
 * 
 *      Return:
 *          matrix: if success
 *          NULL: if fail
 * 
 */
matrix *arange_matrix(size_t width, size_t height);

/*
 *
 *      Function matrix_map
 *
 *      Description: Apply a function to all value of a matrix
 *                   do not create a new matrix
 * 
 *      Arguments:
 *          m: the matrix
 *          height: the number of rows
 * 
 */
void matrix_map(matrix *m, matrix_mapping_function func);

/*
 *
 *      Function matrix_ReLu_initialize
 *
 *      Description: Initialize value of a matrix for ReLu activation
 * 
 *      Arguments:
 *          m: the matrix
 *          n_in: the number of input values
 * 
 */
void matrix_ReLu_initialize(matrix *m, unsigned int n_in);

/*
 *
 *      Function matrix_sig_initialize
 *
 *      Description: Initialize value of a matrix for sig/tanh activation
 * 
 *      Arguments:
 *          m: the matrix
 *          n_in: the number of input values
 * 
 */
void matrix_sig_initialize(matrix *m, unsigned int n_in);

/*
 *
 *      Function copy_matrix
 *
 *      Description: Create a deep copy of a matrix.
 * 
 *      Arguments:
 *          m: the matrix to copy
 * 
 *      Return:
 *          matrix
 * 
 */
matrix *copy_matrix(matrix *m);

/*
 *
 *      Function transpose
 *
 *      Description: Create the transpose of a matrix.
 * 
 *      Arguments:
 *          m: the matrix to make the transpose
 * 
 *      Return:
 *          matrix
 * 
 */
matrix *transpose(matrix *m);

#endif