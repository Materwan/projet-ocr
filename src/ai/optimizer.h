#ifndef OPTIMIZER_H
#define OPTIMIZER_H

#include <common/matrix.h>


typedef struct model model;


/*
 *
 *      Function update
 *
 *      Description: Update the model params
 *
 *      Arguments:
 *          m: the model
 *          dW: the gradients of the weigths
 *          db: the gradients of the bias
 *          learning_rate: the prams factor modification
 *
 *      Return:
 *          0: on success
 *          1: on fail
 *
 */
int update(model *m, matrix **dW, matrix **db, double learning_rate);

#endif