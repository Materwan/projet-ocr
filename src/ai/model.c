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
    if (input->width != m->input_width)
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


// ----------------------------------------------------------------------------
// Save/Load
// ----------------------------------------------------------------------------
static int save_layer(layer *l, FILE *file) {
    size_t size[2];

    fwrite(&l->units, sizeof(size_t), 1, file);
    fwrite(&l->act, sizeof(activation_function), 1, file);

    size[0] = l->weights->width;
    size[1] = l->weights->height;
    fwrite(size, sizeof(size_t), 2, file);
    fwrite(l->weights->values, sizeof(float), size[0] * size[1], file);

    size[0] = l->bias->width;
    size[1] = l->bias->height;
    fwrite(size, sizeof(size_t), 2, file);
    fwrite(l->bias->values, sizeof(float), size[0] * size[1], file);

    return 0;
}


int save_model(model *m, const char *file_path) {
    if (!m || !m->layers || m->nb_layers == 0 || !file_path) return 1;

    FILE *file = fopen(file_path, "wb");
    if (!file) return 1;

    size_t buf[3] = { m->input_width, m->input_height, m->nb_layers };
    fwrite(buf, sizeof(size_t), 3, file);
    fwrite(&m->loss, sizeof(loss_function), 1, file);

    for (size_t i = 0; i < m->nb_layers; i++) {
        if (save_layer(m->layers[i], file)) return 1;
    }

    fclose(file);

    return 0;
}


int read_exact(void *output, size_t elt_size, size_t nb_elt, FILE *file) {
    size_t readed = fread(output, elt_size, nb_elt, file);
    if (readed != nb_elt) return 1;
    return 0;
}


static layer *load_layer(FILE *file) {
    size_t units;
    activation_function act;

    if (read_exact(&units, sizeof(units), 1, file)) return NULL;
    if (read_exact(&act, sizeof(act), 1, file)) return NULL;

    size_t weights_size[2];
    if (read_exact(weights_size, sizeof(*weights_size), 2, file)) return NULL;

    float weights_values[weights_size[0] * weights_size[1]];
    if (
        read_exact(weights_values,
             sizeof(*weights_values),
             weights_size[0] * weights_size[1],
             file)
    ) return NULL;

    size_t bias_size[2];
    if (read_exact(bias_size, sizeof(*bias_size), 2, file)) return NULL;

    float bias_values[bias_size[0] * bias_size[1]];
    if (
        read_exact(bias_values,
             sizeof(*bias_values),
             bias_size[0] * bias_size[1],
             file)
    ) return NULL;

    layer *l = create_layer(units, act);
    if (!l) return NULL;

    matrix *weights = create_matrix(weights_size[0], weights_size[1]);
    if (!weights) {
        free(l);
        return NULL;
    }

    for (size_t i = 0; i < weights_size[0] * weights_size[1]; i++) {
        weights->values[i] = weights_values[i];
    }

    matrix *bias = create_matrix(bias_size[0], bias_size[1]);
    if (!bias) {
        free(l);
        free_matrix(weights);
        return NULL;
    }

    for (size_t i = 0; i < bias_size[0] * bias_size[1]; i++) {
        bias->values[i] = bias_values[i];
    }

    l->weights = weights;
    l->bias = bias;

    return l;
}


model *load_model(const char *file_path) {
    if (!file_path) return NULL;

    FILE *file = fopen(file_path, "rb");
    if (!file) return NULL;

    size_t buf[3];
    if (read_exact(buf, sizeof(size_t), 3, file)) return NULL;
    size_t input_width = buf[0];
    size_t input_height = buf[1];
    size_t nb_layers = buf[2];
    loss_function loss;
    if (read_exact(&loss, sizeof(loss), 1, file)) return NULL;

    layer **layers = malloc(sizeof(layer *) * nb_layers);
    if (!layers) {
        fclose(file);
        return NULL;
    }

    size_t input_width_tmp = input_width;
    size_t input_height_tmp = input_height;

    for (size_t i = 0; i < nb_layers; i++) {
        layer *l = load_layer(file);
        if (!l) {
            for (size_t j = 0; j < i; j++)
                destroy_layer(layers[j]);
            free(layers);
            fclose(file);
            return NULL;
        }

        l->input_width = input_width_tmp;
        l->input_height = input_height_tmp;

        l->output_width = l->units;
        l->output_height = l->input_height;

        input_width_tmp = l->output_width;
        input_height_tmp = l->output_height;

        layers[i] = l;
    }

    model *m = create_model(input_width, input_height, loss);

    m->nb_layers = nb_layers;
    m->layers = layers;
    m->output_width = m->layers[nb_layers - 1]->output_width;
    m->output_height = m->layers[nb_layers - 1]->output_height;

    return m;
}
