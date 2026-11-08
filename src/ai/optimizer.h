#ifndef OPTIMIZER_H
#define OPTIMIZER_H

#include <common/matrix.h>


typedef struct model model;


int update(model *m, matrix **dW, matrix **db, double learning_rate);

#endif