#include <stdlib.h>
#include <stdio.h>

typedef struct {
    float *values;
    unsigned int width, height;
} matrix;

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

matrix *create_matrix(unsigned int witdh, unsigned int height);

/*
 *
 *      Function free_matrix
 *
 *      Description: Free a matrix
 * 
 */

void free_matrix(matrix *matrix);

/*
 *
 *      Function matrix_mul
 *
 *      Description: Calculate the matrix multiplication and return
 *                   a new allocated matrix.
 * 
 *      Arguments:
 *          matrix1: an allocated matrix
 *          matrix2: an allocatde matrix
 * 
 *      Return:
 *          matrix: the resulted matrix if success
 *          NULL: if fail
 * 
 */

matrix *matrix_mul(matrix *matrix1, matrix *matrix2);

/*
 *
 *      Function print_mat
 *
 *      Description: Display a matrix.
 * 
 *      Arguments:
 *          matrix: an allocated matrix
 * 
 */

void print_mat(matrix *matrix);