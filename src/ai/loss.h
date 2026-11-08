#ifndef LOSS_H
#define LOSS_H

#include <common/matrix.h>

typedef struct model model;

/*
 *
 *      Function compute_loss
 *
 *      Description: Compute the loss of the last prediction of a model
 *
 *      Arguments:
 *          m: the model
 *          y_true: the excpected values
 *
 *      Return:
 *          double: the loss
 */
double compute_loss(model *m, matrix *y_true);

/*
 *
 *      Function loss_derivative
 *
 *      Description: Calculate the derivate of the loss of the activations
 *
 *      Arguments:
 *          m: the model
 *          y_true: the excpected values
 *          dZ: the activation gradient
 *
 */
void loss_derivative(model *m, matrix *y_true, matrix *dZ);

#endif