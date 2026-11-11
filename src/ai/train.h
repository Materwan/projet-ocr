#ifndef TRAIN_H
#define TRAIN_H

#include <ai/model.h>
#include <ai/optimizer.h>
#include <ai/dataset.h>
#include <common/loading.h>


/*
 *
 *      Function back_propagation
 *
 *      Description: Calculate the gradient of the prams
 *                   (LOSS_BCE needs a SIG output layer, LOSS_CCE a SOFTMAX
 *                   one, and SOFTMAX is only allowed on the output layer)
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
 *                   free and set to null, the histories
 *                   The accuracy is a 0.5 threshold for a single output, and
 *                   top-1 (the biggest output is a label) for several
 *
 *      Arguments:
 *          m: the model
 *          train: the train dataset
 *          val: the validation dataset (optionnal)
 *          epoch: the number of turns
 *          lr: the learning rate
 *          batch_size: the size of each batch
 *          *_losses: the losses history (optionnal)
 *          *_accuracies: the accuracies history (optionnal)
 *
 *      Return:
 *          0: if success
 *          1: for bad argument
 *          2: for forward propagation error
 *          3: for backward propagation error
 *          4: for update error
 *          5: for allocation fail
 *
 */
int train(
    model *m,
    dataset *train,
    dataset *val,
    size_t epoch,
    float lr,
    size_t batch_size,
    float **train_losses,
    float **train_accuracies,
    float **val_losses,
    float **val_accuracies
);

#endif