#ifndef AI_H
#define AI_H

#include "array.h"
#include "matrix.h"
#include "random.h"

#include <string.h>
#include <math.h>


#define LOSS_EPS 1e-12
#define MAX_UNITS 16384
#define MAX_INPUT_SIZE 16384


typedef enum {
    RELU,
    SIG,
    NONE
} activation_function;


typedef enum {
    LOSS_MSE,
    LOSS_BCE
} loss_function;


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

typedef struct {
    size_t input_width;
    size_t input_height;

    layer **layers;
    size_t nb_layers;
    loss_function loss;
    
    size_t output_width;
    size_t output_height;
} model;


/*
 *
 *      Function create_dense_layer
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
layer* create_dense_layer(size_t units, activation_function activation);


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
model *create_model(
    size_t input_width,
    size_t input_height,
    loss_function loss
);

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
 *      Return:
 *          0: on success
 *          1: on fail
 * 
 */
int add_layer(model *m, layer *l);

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
 *      Return:
 *          0: on success
 *          1: on fail
 *          2: on layer init fail
 * 
 */
int init_model(model *m);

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

/*
 *
 *      Function forward_propagation
 *
 *      Description: Calculate the prediction of the model for an input
 * 
 *      Arguments:
 *          m: the model
 *          input: the input values
 * 
 *      Return:
 *          matrix: the prediction
 * 
 */
matrix *forward_propagation(model *m, matrix *input);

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
 *      Function back_propagation
 *
 *      Description: Calculate the gradient of the prams
 * 
 *      Arguments:
 *          m: the model
 *          dW: the gradients of the weigths
 *          db: the gradients of the bias
 *          learning_rate: the prams factor modification
 * 
 *      Return:
 *          0: on success
 *          1: on fail
 * 
 */
int update(model *m, matrix **dW, matrix **db, double learning_rate);

/*
 *
 *      Function compute_loss
 * 
 *      Description: Compute the loss of the last prediction of a model
 * 
 *      Arguments:
 *          m: the model
 *          y_true: the excpected values
 * 
 *      Return:
 *          double: the loss
 */
double compute_loss(model *m, matrix *y_true);

/*
 * 
 *      Function loss_derivative
 * 
 *      Description: Calculate the derivate of the loss of the activations
 * 
 *      Arguments:
 *          m: the model
 *          y_true: the excpected values
 *          dZ: the activation gradient
 * 
 */
void loss_derivative(model *m, matrix *y_true, matrix *dZ);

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

int ai_example(void);

#endif