#include "../include/ai.h"


// ----------------------------------------------------------------------------
// Create
// ----------------------------------------------------------------------------
layer* create_dense_layer(size_t units) {
    layer *res = malloc(sizeof(layer));
    
    res->units = units;

    res->weights = NULL;
    res->bias = NULL;

    res->last_act = NULL;
    res->last_in = NULL;

    return res;
}


model *create_model(size_t input_width, size_t input_height) {
    model *res = malloc(sizeof(model));

    res->input_width = input_width;
    res->input_height = input_height;

    res->layers = NULL;
    res->nb_layers = 0;

    return res;
}


void add_layer(model *m, layer *l) {
    if (!m->layers) m->layers = malloc(sizeof(layer *));
    else {
        layer **tmp = realloc(m->layers, sizeof(layer *) * (m->nb_layers + 1));
        if (!tmp) exit(EXIT_FAILURE);
        m->layers = tmp;
    }

    m->nb_layers++;
    m->layers[m->nb_layers - 1] = l;
}


// ----------------------------------------------------------------------------
// Destroy
// ----------------------------------------------------------------------------
void destroy_layer(layer *l) {
    if (l->weights) free_matrix(l->weights);
    if (l->bias) free_matrix(l->bias);
    if (l->last_in) free_matrix(l->last_in);
    if (l->last_act) free_matrix(l->last_act);
    free(l);
}


void destroy_model(model *m) {
    for (size_t i = 0; i < m->nb_layers; i++)
        destroy_layer(m->layers[i]);
    free(m->layers);
    free(m);
}


// ----------------------------------------------------------------------------
// Initialize
// ----------------------------------------------------------------------------
static void init_dense_layer(layer *l) {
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
}


void init_model(model *m) {
    size_t input_width = m->input_width;
    size_t input_height = m->input_height;

    for (size_t i = 0; i < m->nb_layers; i++) {
        layer *l = m->layers[i];

        l->last_in = NULL;
        l->last_act = NULL;

        l->input_width = input_width;
        l->input_height = input_height;

        init_dense_layer(l);

        input_width = l->output_width;
        input_height = l->output_height;
    }

    m->output_width = m->layers[m->nb_layers - 1]->output_width;
    m->output_height = m->layers[m->nb_layers - 1]->output_height;
}


// ----------------------------------------------------------------------------
// Summary
// ----------------------------------------------------------------------------
void summary(model *m) {
    printf("Model summary\n");
    char buff[256];
    snprintf(buff, 256, "(%ld, %ld)", m->input_width, m->input_height);
    printf("Input : %s\n", buff);
    for (size_t i = 0; i < m->nb_layers; i++) {
        snprintf(
            buff,
            256,
            "(%ld, %ld)",
            m->layers[i]->output_width,
            m->layers[i]->output_height
        );
        printf("%s\t\t | output : %s\n", "Dense", buff);
    }
}


// ----------------------------------------------------------------------------
// Manipulation
// ----------------------------------------------------------------------------
static matrix *forward_layer(layer *l, matrix *input) {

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
    free_matrix(tmp);
    
    if (l->last_act) free_matrix(l->last_act);
    l->last_act = copy_matrix(res);

    return res;
}


matrix *forward_propagation(model *m, matrix *input) {

    matrix *last = forward_layer(m->layers[0], input);
    if (!last) return NULL;

    for (size_t i = 1; i < m->nb_layers; i++) {
        matrix *tmp = forward_layer(m->layers[i], last);
        free_matrix(last);
        if (!tmp) return NULL;
        last = tmp;
    }

    return last;
}


int back_propagation(model *m, matrix *y_true, matrix ***dW, matrix ***db) {
    if (!m || !m->layers || !y_true || !dW || !db) return 1;
    if (y_true->width != m->layers[m->nb_layers - 1]->last_act->width ||
        y_true->height != m->layers[m->nb_layers - 1]->last_act->height)
    return 1;

    layer *output_layer = m->layers[m->nb_layers - 1];
    matrix **weight_grads = calloc(m->nb_layers, sizeof(matrix *));
    matrix **bias_grads = calloc(m->nb_layers, sizeof(matrix *));

    if (!weight_grads || !bias_grads) {
        free(weight_grads);
        free(bias_grads);
        return 1;
    }

    matrix *negative_y = matrix_mul_scal(y_true, -1.0);
    matrix *dZ = matrix_add(output_layer->last_act, negative_y);
    free_matrix(negative_y);

    const double batch_size = (double)y_true->height;
    for (size_t i = m->nb_layers; i > 0; i--) {

        matrix *input_transpose = transpose(m->layers[i - 1]->last_in);
        matrix *weight_sum = matrix_mul(input_transpose, dZ);
        free_matrix(input_transpose);

        weight_grads[i - 1] = matrix_mul_scal(weight_sum, 1.0 / batch_size);
        free_matrix(weight_sum);

        bias_grads[i - 1] = create_matrix(dZ->width, 1);
        for (size_t x = 0; x < dZ->width; x++) {
            double sum = 0.0;
            for (size_t y = 0; y < dZ->height; y++) {
                sum += *get_matrix_elt(dZ, x, y);
            }
            *get_matrix_elt(bias_grads[i - 1], x, 0) = sum / batch_size;
        }

        if (i > 0) {
            matrix *weights_transpose = transpose(m->layers[i - 1]->weights);
            matrix *previous_dZ = matrix_mul(dZ, weights_transpose);
            free_matrix(dZ);
            free_matrix(weights_transpose);
            dZ = previous_dZ;
        }
    }

    free_matrix(dZ);
    *dW = weight_grads;
    *db = bias_grads;
    return 0;
}
