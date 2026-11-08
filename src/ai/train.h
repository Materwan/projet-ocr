#ifndef TRAIN_H
#define TRAIN_H

#include <ai/model.h>

int back_propagation(model *m, matrix *y_true, matrix ***dW, matrix ***db);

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