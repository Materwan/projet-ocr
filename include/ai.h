#ifndef AI_H
#define AI_H

#include "utils_array.h"
#include "utils_matrix.h"
#include "utils_random.h"

#include <string.h>

typedef enum {
    DENSE,
    CONV2D,
    MAXPOOL2D
} layer_type;


typedef enum {
    ReLu,
    SIG,
    TANH,
    NONE
} activation_function;


typedef struct {
    matrix *weights;
    matrix *bias;

    size_t units;       // Number of neurones
} dense_layer;

typedef struct {
    array *kernels;
    matrix *bias;

    size_t stride;      // The space between each calcul
    size_t padding;     // The padding policy
    size_t k_size;      // The width, height kernel
    size_t filter;      // Number of filters
} conv2d_layer;

typedef struct {
    size_t poll_size;   // The width, height of the pooling
    size_t stride;      // The space between each calcul
} maxpool2d_layer;

typedef struct {
    layer_type type;
    activation_function activation;

    union {
        dense_layer dense;
        conv2d_layer conv;
        maxpool2d_layer maxpool;
    } data;

    size_t *input_shape;    // Shape
    size_t input_dim;       // Nb dimensions
    size_t *output_shape;   // Shape
    size_t output_dim;      // Nb dimensions
} layer;

typedef struct {
    size_t *input_shape;    // Shape
    size_t input_dim;       // Nb dimensions
    layer **layers;
    size_t nb_layers;
    size_t *output_shape;   // Shape
    size_t output_dim;      // Nb dimensions
} model;


typedef struct {
    size_t *shape;
    size_t dim;
    size_t size;
    matrix **matrixs;
} tensor;


/*
 *
 *      Function create_dense_layer
 *
 *      Description: Create a non initialized dense layer
 * 
 *      Arguments:
 *          units: the number of neurones
 *          act: the activation function
 * 
 *      Return:
 *          layer: if success
 *          NULL: if fail
 * 
 */
layer* create_dense_layer(size_t units, activation_function act);

/*
 *
 *      Function create_conv2d_layer
 *
 *      Description: Create a non initialized convolution layer
 * 
 *      Arguments:
 *          filter: the number of filters
 *          k_size: the size of the kernel
 *          stride: the space between each calcul
 *          padding: the padding state
 *          act: the activation function
 * 
 *      Return:
 *          layer: if success
 *          NULL: if fail
 * 
 */
layer* create_conv2d_layer(
    size_t filter,
    size_t k_size,
    size_t stride,
    size_t padding,
    activation_function act
);

/*
 *
 *      Function create_maxpool_layer
 *
 *      Description: Create a maxpooling layer
 * 
 *      Arguments:
 *          pool_size: the size of the pooling
 *          stride: the space between each calcul
 * 
 *      Return:
 *          layer: if success
 *          NULL: if fail
 * 
 */
layer* create_maxpool_layer(size_t pool_size, size_t stride);

/*
 *
 *      Function create_model
 *
 *      Description: Create a non initialized model
 * 
 *      Arguments:
 *          input_shape: the shape of the inputs
 *          input_dim: the dimensions of the inputs
 * 
 *      Return:
 *          model: if success
 *          NULL: if fail
 * 
 */
model *create_model(size_t *input_shape, size_t input_dim);

/*
 *
 *      Function add_layer
 *
 *      Description: Add a layer add the end of a model
 * 
 *      Arguments:
 *          m: the model
 *          l: the layer to add
 * 
 */
void add_layer(model *m, layer *l);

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
 *      Function destroy_model
 *
 *      Description: Destroy a model and all the layers
 * 
 *      Arguments:
 *          m: the model
 * 
 */
void destroy_model(model *m);

/*
 *
 *      Function init_model
 *
 *      Description: Initialize all layers in/out shapes and param
 * 
 *      Arguments:
 *          m: the model
 * 
 */
void init_model(model *m);

/*
 *
 *      Function summary
 *
 *      Description: Display a summary of the model layers
 * 
 *      Arguments:
 *          m: the model
 * 
 */
void summary(model *m);


void free_tensor(tensor *t);


void print_tensor(tensor *t);


tensor *array_to_tensor(array *a);


tensor *forward_propagation(model *m, tensor *input);

#endif