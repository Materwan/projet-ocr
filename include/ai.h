#ifndef AI_H
#define AI_H

#include "utils_array.h"
#include "utils_matrix.h"
#include "utils_random.h"

#include <string.h>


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
model *create_model(size_t input_width, size_t input_height, loss_function loss);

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


matrix *forward_propagation(model *m, matrix *input);

/*
 * On success, returns one allocated weight and bias gradient per layer.
 * The caller must pass NULL-initialized outputs and free each matrix and
 * both arrays.
 */
int back_propagation(model *m, matrix *y_true, matrix ***dW, matrix ***db);


void update(model *m, matrix **dW, matrix **db, double learning_rate);


double activation_derivative(activation_function act, double z);

/*
 * Loss courante du modèle (dernier forward obligatoire) :
 * MSE = moyenne des carrés, BCE = log loss binaire.
 * Renvoie -1.0 si les formes ne correspondent pas.
 */
double compute_loss(model *m, matrix *y_true);

/*
 * Remplit dZ (déjà alloué, forme du dernier last_act) avec
 * dL/dz de la couche de sortie, par échantillon. Formes déjà validées.
 */
void loss_derivative(model *m, matrix *y_true, matrix *dZ);

#endif