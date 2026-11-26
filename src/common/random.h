#ifndef RANDOM_H
#define RANDOM_H

#include <stdlib.h>
#include <stdio.h>
#include <time.h>
#include <math.h> // !! Need "-lm" during compilation, after everything

/*
 *
 *      Function get_random
 *
 *      Description: Give a random number, |n| < max
 *
 *      Arguments:
 *          n: the min/max value
 *
 *      Return:
 *          float: a random number
 *
 */
float get_random(float max);

/*
 *
 *      Function random_weight_ReLu
 *
 *      Description: Give a random initial weight for a ReLu layer
 *                   (respecting He initialization)
 *
 *      Arguments:
 *          n_in: the number of neurone on the previous layer
 *
 *      Return:
 *          float: a random number
 *
 */
float random_weight_ReLu(unsigned int n_in);

/*
 *
 *      Function random_weight_sig
 *
 *      Description: Give a random initial weight for a sigmoid/tanh layer
 *                   (respecting Xavier/Glorot initialization)
 *
 *      Arguments:
 *          n_in: the number of neurone on the previous layer
 *
 *      Return:
 *          float: a random number
 *
 */
float random_weight_sig(unsigned int n_in);

#endif
