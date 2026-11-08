#ifndef LAYER_H
#define LAYER_H

#include <common/matrix.h>
#include <common/random.h>


#define MAX_UNITS 16384


typedef enum {
    RELU,
    SIG,
    NONE
} activation_function;

typedef struct {

    matrix *weights;
    matrix *bias;

    size_t units;
    activation_function act;

    matrix *last_in;
    matrix *last_z;
    matrix *last_act;

    size_t input_width;
    size_t input_height;
    size_t output_width;
    size_t output_height;
} layer;


/*
 *
 *      Function create_layer
 *
 *      Description: Create a non initialized dense layer
 *
 *      Arguments:
 *          units: the number of neurones
 *
 *      Return:
 *          layer: if success
 *          NULL: if fail
 *
 */
layer* create_layer(size_t units, activation_function activation);

/*
 *
 *      Function init_layer
 *
 *      Description: Initialize a layers in/out shapes and param
 *
 *      Arguments:
 *          l: the layer
 *
 *      Return:
 *          0: on success
 *          1: on fail
 *
 */
int init_layer(layer *l);

/*
 *
 *      Function destroy_layer
 *
 *      Description: Destroy a layer
 *
 *      Arguments:
 *          l: the layer
 *
 */
void destroy_layer(layer *l);

/*
 *
 *      Function activation_derivative
 *
 *      Description: Give the value of the derivate of the
 *                   activation function on z act'(z)
 *
 *      Arguments:
 *          act: the activation function
 *          z: the value at which calculate the derivate
 *
 *      Return:
 *          double: the derivate at z
 *
 */
double activation_derivative(activation_function act, double z);

/* Compute the layer's output for `input` (stores last_in/last_z/last_act). */
matrix *forward_layer(layer *l, matrix *input);

/* Multiply dZ in place by act'(last_z) of layer `l`. */
void apply_activation_derivative(layer *l, matrix *dZ);

#endif