#include <ai/layer.h>


// ----------------------------------------------------------------------------
// Create
// ----------------------------------------------------------------------------
layer* create_layer(size_t units, activation_function activation) {
    if (units == 0 || units > MAX_UNITS) return NULL;
    layer *res = malloc(sizeof(layer));

    res->units = units;
    res->act = activation;

    res->weights = NULL;
    res->bias = NULL;

    res->last_act = NULL;
    res->last_z = NULL;
    res->last_in = NULL;

    return res;
}


// ----------------------------------------------------------------------------
// Initialize
// ----------------------------------------------------------------------------
int init_layer(layer *l) {
    if (!l) return 1;
    l->weights = create_matrix(
        l->units,
        l->input_width
    );
    matrix_ReLu_initialize(
        l->weights,
        l->input_width
    );

    l->bias = matrix_fill(l->units, 1, 0);

    l->output_width = l->units;
    l->output_height = l->input_height;

    return 0;
}


// ----------------------------------------------------------------------------
// Destroy
// ----------------------------------------------------------------------------
void destroy_layer(layer *l) {
    if (!l) return;
    if (l->weights) free_matrix(l->weights);
    if (l->bias) free_matrix(l->bias);
    if (l->last_in) free_matrix(l->last_in);
    if (l->last_z) free_matrix(l->last_z);
    if (l->last_act) free_matrix(l->last_act);
    free(l);
}


// ----------------------------------------------------------------------------
// Forward
// ----------------------------------------------------------------------------
static double ReLu(double x) {
    if (x > 0) return x;
    else return 0;
}


static double sigmoid(double x) {
    return 1.0 / (1.0 + exp(-x));
}


matrix *forward_layer(layer *l, matrix *input) {

    if (l->last_in) free_matrix(l->last_in);
    l->last_in = copy_matrix(input);

    matrix *tmp = matrix_mul(input, l->weights);
    if (!tmp) return NULL;

    matrix *res = create_matrix(tmp->width, tmp->height);
    if (!res) {
        free_matrix(tmp);
        return NULL;
    }

    for (size_t y = 0; y < res->height; y++) {
        for (size_t x = 0; x < res->width; x++) {
            *get_matrix_elt(res, x, y) = *get_matrix_elt(tmp, x, y)
                + *get_matrix_elt(l->bias, x, 0);
        }
    }

    if (l->last_z) free_matrix(l->last_z);
    l->last_z = copy_matrix(res);

    if (l->act == RELU) matrix_map(res, ReLu);
    else if (l->act == SIG) matrix_map(res, sigmoid);
    free_matrix(tmp);

    if (l->last_act) free_matrix(l->last_act);
    l->last_act = copy_matrix(res);

    return res;
}


// ----------------------------------------------------------------------------
// Backward
// ----------------------------------------------------------------------------
static double ReLu_derivate(double x) {
    if (x > 0) return 1;
    else return 0;
}


static double sigmoid_derivate(double x) {
    return sigmoid(x) * (1.0 - sigmoid(x));
}


void apply_activation_derivative(layer *l, matrix *dZ) {
    if (l->act == NONE || !l->last_z) return;

    for (size_t y = 0; y < dZ->height; y++) {
        for (size_t x = 0; x < dZ->width; x++) {
            double z = *get_matrix_elt(l->last_z, x, y);
            double d = ((l->act == RELU) ?
                ReLu_derivate(z) : sigmoid_derivate(z));
            *get_matrix_elt(dZ, x, y) *= d;
        }
    }
}


double activation_derivative(activation_function act, double z) {
    if (act == RELU) return ReLu_derivate(z);
    if (act == SIG) return sigmoid_derivate(z);
    return 1.0;
}