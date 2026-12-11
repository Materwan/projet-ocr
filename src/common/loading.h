#ifndef LOADING_H
#define LOADING_H

#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <time.h>
#include <math.h>

typedef struct loader {

    struct timespec start;
    struct timespec last;

    size_t nb_step;
    size_t step;
    size_t samples;
    double average_step_seconds;

} loader;


loader *start_loader(size_t nb_step);


void update_loader(loader *l, size_t step);


void display_loader(loader *l);

#endif