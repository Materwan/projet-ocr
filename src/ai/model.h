#ifndef MODEL_H
#define MODEL_H

#include <common/matrix.h>
#include <common/random.h>

#include <ai/layer.h>
#include <ai/loss.h>

#define LOSS_EPS 1e-12
#define MAX_INPUT_SIZE 16384


typedef enum {
    LOSS_MSE,
    LOSS_BCE,
    LOSS_CCE
} loss_function;


typedef struct model {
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
 *      Function save_model
 *
 *      Description: Save the model weights
 *
 *      Arguments:
 *          m: the model
 *          file_path: the file to write
 *
 *      Return:
 *          0: on success
 *          1: on fail
 *
 */
int save_model(model *m, const char *file_path);

/*
 *
 *      Function load_model
 *
 *      Description: Load a model weight from file
 *
 *      Arguments:
 *          file_path: the file to read
 *
 *      Return:
 *          model: on success
 *          NULL: on fail
 *
 */
model *load_model(const char *file_path);

#endif