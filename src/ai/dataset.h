#ifndef DATASET_H
#define DATASET_H

#include <stdlib.h>
#include <omp.h>
#include <common/matrix.h>
#include <image/image.h>

#define NB_USED_THREADS 8

typedef struct dataset {

    matrix *X;
    matrix *y;

    size_t nb_sample;

} dataset;


dataset *load_dataset(const char *path);


void free_dataset(dataset *d);

#endif