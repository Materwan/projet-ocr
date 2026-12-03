#ifndef ACTIVATION_H
#define ACTIVATION_H

#include <common/matrix.h>
#include <math.h>

typedef struct layer layer;


typedef enum activation_function {
    RELU,
    SIG,
    SOFTMAX,
    NONE
} activation_function;


float ReLu(float x);

float sigmoid(float x);

/*
 *
 *      Function softmax
 *
 *      Description: Apply the softmax on every line of a matrix, in place:
 *                   each line becomes positive values that sum to 1
 *                   (SOFTMAX is only supported on the output layer, with
 *                   LOSS_CCE)
 *
 *      Arguments:
 *          m: the matrix
 *
 */
void softmax(matrix *m);

void apply_activation_derivative(layer *l, matrix *dZ);

/*
 *
 *      Function activation_derivative
 *
 *      Description: Give the value of the derivate of the
 *                   activation function on z act'(z)
 *
 *      Arguments:
 *          act: the activation function
 *          z: the value at which calculate the derivate
 *
 *      Return:
 *          float: the derivate at z
 *
 */
float activation_derivative(activation_function act, float z);

#endif