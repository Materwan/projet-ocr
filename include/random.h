#ifndef UTILS_RANDOM_H
#define UTILS_RANDOM_H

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
 *          double: a random number
 * 
 */
double get_random(double max);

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
 *          double: a random number
 * 
 */
double random_weight_ReLu(unsigned int n_in);

/*
 *
 *      Function random_weight_sig
 *
 *      Description: Give a random initial weight for a sigmoïd/tanh layer
 *                   (respecting Xavier/Glorot initialization)
 * 
 *      Arguments:
 *          n_in: the number of neurone on the previous layer
 * 
 *      Return:
 *          double: a random number
 * 
 */
double random_weight_sig(unsigned int n_in);

#endif
