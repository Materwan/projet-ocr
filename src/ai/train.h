#ifndef TRAIN_H
#define TRAIN_H

#include <ai/model.h>
#include <ai/optimizer.h>


/*
 *
 *      Function back_propagation
 *
 *      Description: Calculate the gradient of the prams
 *
 *      Arguments:
 *          m: the model
 *          y_true: the expected output
 *          dW: the gradients of the weigths
 *          db: the gradients of the bias
 *
 *      Return:
 *          0: on success
 *          1: on fail
 *
 */
int back_propagation(model *m, matrix *y_true, matrix ***dW, matrix ***db);

/*
 *
 *      Function train
 *
 *      Description: The main loop of model training
 *
 *      Arguments:
 *          m: the model
 *          X: the inputs
 *          y_true: the excpected values
 *          epoch: the number of turns
 *          lr: the learning rate
 *          losses: the losses history
 *          accuracies: the accuracies history
 *
 *      Return:
 *          0: if success
 *          1: for bad argument
 *          2: for forward propagation error
 *          3: for backward propagation error
 *          4: for update error
 *
 */
int train(
    model *m,
    matrix *X,
    matrix *y_true,
    size_t epoch,
    double lr,
    double **losses,
    double **accuracies
);

#endif