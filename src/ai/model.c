#include <ai/model.h>


// ----------------------------------------------------------------------------
// Create
// ----------------------------------------------------------------------------
model *create_model(
    size_t input_width,
    size_t input_height,
    loss_function loss
) {
    if (input_width == 0 || input_height == 0) return NULL;
    if (input_width > MAX_INPUT_SIZE || input_height > MAX_INPUT_SIZE)
        return NULL;
    model *res = malloc(sizeof(model));

    res->input_width = input_width;
    res->input_height = input_height;

    res->layers = NULL;
    res->nb_layers = 0;
    res->loss = loss;

    return res;
}


int add_layer(model *m, layer *l) {
    if (!m || !l) return 1;
    if (!m->layers) m->layers = malloc(sizeof(layer *));
    else {
        layer **tmp = realloc(m->layers, sizeof(layer *) * (m->nb_layers + 1));
        if (!tmp) exit(EXIT_FAILURE);
        m->layers = tmp;
    }

    m->nb_layers++;
    m->layers[m->nb_layers - 1] = l;

    return 0;
}


// ----------------------------------------------------------------------------
// Destroy
// ----------------------------------------------------------------------------
void destroy_model(model *m) {
    if (!m) return;
    if (m->layers) {
        for (size_t i = 0; i < m->nb_layers; i++)
            destroy_layer(m->layers[i]);
        free(m->layers);
    }
    free(m);
}


// ----------------------------------------------------------------------------
// Initialize
// ----------------------------------------------------------------------------
int init_model(model *m) {
    if (!m || m->nb_layers == 0) return 1;
    size_t input_width = m->input_width;
    size_t input_height = m->input_height;

    for (size_t i = 0; i < m->nb_layers; i++) {
        layer *l = m->layers[i];

        l->input_width = input_width;
        l->input_height = input_height;

        if (init_layer(l)) return 2;

        input_width = l->output_width;
        input_height = l->output_height;
    }

    m->output_width = m->layers[m->nb_layers - 1]->output_width;
    m->output_height = m->layers[m->nb_layers - 1]->output_height;

    return 0;
}


// ----------------------------------------------------------------------------
// Summary
// ----------------------------------------------------------------------------
void summary(model *m) {
    printf("Model summary\n");
    char buff[256];
    snprintf(buff, 256, "(%lu, %lu)",
        (unsigned long)m->input_width, (unsigned long)m->input_height
    );
    printf("Input : %s\n", buff);
    for (size_t i = 0; i < m->nb_layers; i++) {
        snprintf(
            buff,
            256,
            "(%lu, %lu)",
            (unsigned long)m->layers[i]->output_width,
            (unsigned long)m->layers[i]->output_height
        );
        printf("%s\t\t | output : %s\n", "Dense", buff);
    }
}


// ----------------------------------------------------------------------------
// Forward
// ----------------------------------------------------------------------------
matrix *forward_propagation(model *m, matrix *input) {
    if (input->width != m->input_width || input->height != m->input_height)
        return NULL;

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
