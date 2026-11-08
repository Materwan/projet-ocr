#ifndef ACTIVATION_H
#define ACTIVATION_H

#include <common/matrix.h>
#include <math.h>

typedef struct layer layer;


typedef enum activation_function {
    RELU,
    SIG,
    NONE
} activation_function;


double ReLu(double x);

double sigmoid(double x);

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
 *          double: the derivate at z
 *
 */
double activation_derivative(activation_function act, double z);

#endif