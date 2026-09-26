#ifndef UTILS_MATRIX_H
#define UTILS_MATRIX_H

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
 *      Function get_elt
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
float *get_elt(matrix *matrix, int x, int y);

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
 *      Function matrix_add
 *
 *      Description: Calculate the matrix addition and return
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
matrix *matrix_add(matrix *matrix1, matrix *matrix2);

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

/*
 *
 *      Function matrix_compare
 *
 *      Description: Verify if 2 matrix is equal (aij = bij)
 * 
 *      Arguments:
 *          matrix1: an allocated matrix
 *          matrix2: an allocatde matrix
 * 
 *      Return:
 *          int: 1 if equal, -1 if any matrix is NULL, 0 else
 * 
 */
int matrix_compare(matrix *matrix1, matrix *matrix2);

#endif
