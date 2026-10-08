#include "../include/ai.h"

layer* create_dense_layer(size_t units, activation_function act) {
    layer *res = malloc(sizeof(layer));

    res->type = DENSE;
    res->activation = act;

    res->data.dense.units = units;

    res->data.dense.weights = NULL;
    res->data.dense.bias = NULL;

    return res;
}


layer* create_conv2d_layer
(
    size_t filter,
    size_t k_size,
    size_t stride,
    size_t padding,
    activation_function act
) {
    layer *res = malloc(sizeof(layer));

    res->type = CONV2D;
    res->activation = act;
    
    res->data.conv.filter = filter;
    res->data.conv.k_size = k_size;
    res->data.conv.stride = stride;
    res->data.conv.padding = padding;

    res->data.conv.kernels = NULL;
    res->data.conv.bias = NULL;

    return res;
}


layer* create_maxpool_layer(size_t pool_size, size_t stride) {
    layer *res = malloc(sizeof(layer));

    res->type = MAXPOOL2D;
    res->activation = NONE;

    res->data.maxpool.poll_size = pool_size;
    res->data.maxpool.stride = stride;

    return res;
}


model *create_model(
    size_t *input_shape,
    size_t input_dim
) {
    model *res = malloc(sizeof(model));
    res->layers = NULL;
    res->nb_layers = 0;
    res->input_shape = input_shape;
    res->input_dim = input_dim;
    return res;
}


void add_layer(model *m, layer *l) {
    layer **tmp = realloc(m->layers, sizeof(layer *) * (m->nb_layers + 1));
    if (!tmp) return;
    m->nb_layers++;
    m->layers = tmp;
    m->layers[m->nb_layers - 1] = l;
}


void destroy_layer(layer *l) {
    if (l->input_shape) free(l->input_shape);
    if (l->output_shape) free(l->output_shape);
    if (l->type == DENSE) {
        if (l->data.dense.weights) free_matrix(l->data.dense.weights);
        if (l->data.dense.bias) free_matrix(l->data.dense.bias);
    } else if (l->type == CONV2D) {
        if (l->data.conv.kernels)free_array(l->data.conv.kernels);
        if (l->data.conv.bias) free_matrix(l->data.conv.bias);
    }
    free(l);
}


void destroy_model(model *m) {
    for (size_t i = 0; i < m->nb_layers; i++) {
        destroy_layer(m->layers[i]);
    }
    free(m->input_shape);
    free(m->layers);
    free(m);
}


static void init_dense_layer(layer *l) {
    l->data.dense.weights = create_matrix(
        l->data.dense.units,
        l->input_shape[l->input_dim - 1]
    );

    l->data.dense.bias = matrix_fill(l->data.dense.units, 1, 0);

    l->output_shape = copy_shape(l->input_shape, l->input_dim);
    l->output_shape[l->input_dim - 1] = l->data.dense.units;

    l->output_dim = l->input_dim;

    if (l->activation == ReLu)
        matrix_ReLu_initialize(
            l->data.dense.weights,
            l->input_shape[l->input_dim - 1]
        );
    else if (l->activation == SIG || l->activation == TANH)
        matrix_sig_initialize(
            l->data.dense.weights,
            l->input_shape[l->input_dim - 1]
        );

}


static void init_conv_layer(layer *l) {
    size_t *ker_shape = malloc(sizeof(size_t) * 4);
    ker_shape[0] = l->data.conv.k_size;
    ker_shape[1] = l->data.conv.k_size;
    ker_shape[2] = l->input_shape[l->input_dim - 1];
    ker_shape[3] = l->data.conv.filter;
    l->data.conv.kernels = array_fill(ker_shape, 4, 0);

    l->data.conv.bias = matrix_fill(
        l->data.conv.filter, 1, 0
    );

    l->output_shape = copy_shape(l->input_shape, l->input_dim);

    double k_size = (double)l->data.conv.k_size;
    double stride = (double)l->data.conv.stride;
    double padding = (double)l->data.conv.padding;
    double input_width = (double)l->input_shape[l->input_dim - 3];
    double input_height = (double)l->input_shape[l->input_dim - 2];

    l->output_shape[l->input_dim - 3] = (size_t)(
        (input_width + 2 * padding - (k_size - 1) - 1)
        / stride
        + 1
    );
    l->output_shape[l->input_dim - 2] = (size_t)(
        (input_height + 2 * padding - (k_size - 1) - 1)
        / stride
        + 1
    );
    l->output_shape[l->input_dim - 1] = l->data.conv.filter;

    l->output_dim = l->input_dim;

}


static void init_maxpool_layer(layer *l) {
    l->output_shape = copy_shape(l->input_shape, l->input_dim);

    double pool_size = (double)l->data.maxpool.poll_size;
    double stride = (double)l->data.maxpool.stride;
    double input_width = (double)l->input_shape[l->input_dim - 3];
    double input_height = (double)l->input_shape[l->input_dim - 2];

    l->output_shape[l->input_dim - 3] = (size_t)floor(
        (input_width - pool_size) / stride
    ) + 1;
    l->output_shape[l->input_dim - 2] = (size_t)floor(
        (input_height - pool_size) / stride
    ) + 1;

    l->output_dim = l->input_dim;
}


void init_model(model *m) {
    size_t *shape = m->input_shape;
    size_t dim = m->input_dim;
    for (size_t i = 0; i < m->nb_layers; i++) {
        layer *l = m->layers[i];

        l->input_shape = copy_shape(shape, dim);
        l->input_dim = dim;

        if (l->type == DENSE) init_dense_layer(l);
        else if (l->type == CONV2D) init_conv_layer(l);
        else if (l->type == MAXPOOL2D) init_maxpool_layer(l);

        shape = l->output_shape;
        dim = l->output_dim;

    }
    m->output_shape = m->layers[m->nb_layers - 1]->output_shape;
    m->output_dim = m->layers[m->nb_layers - 1]->output_dim;
}


static char *shape_to_string(size_t *shape, size_t dim) {
    char res[1000] = "(";
    char buff[100];
    for (size_t i = 0; i < dim - 1; i++) {
        snprintf(buff, 100, "%lu ", (unsigned long)shape[i]);
        strcat(res, buff);
    }
    snprintf(buff, 100, "%lu", (unsigned long)shape[dim - 1]);
    strcat(res, buff);
    strcat(res, ")");
    return strdup(res);
}


void summary(model *m) {
    printf("Model summary\n");
    char *buff = shape_to_string(m->input_shape, m->input_dim);
    printf("Input : %s\n", buff);
    free(buff);
    for (size_t i = 0; i < m->nb_layers; i++) {
        buff = shape_to_string(
            m->layers[i]->output_shape, m->layers[i]->output_dim
        );
        if (m->layers[i]->type == DENSE)
            printf("%s\t\t | output : %s\n", "Dense", buff);
        else if (m->layers[i]->type == CONV2D)
            printf("%s\t\t | output : %s\n", "Conv2D", buff);
        else if (m->layers[i]->type == MAXPOOL2D)
            printf("%s\t | output : %s\n", "MaxPool2D", buff);
        free(buff);
    }
}


static tensor *create_tensor(size_t *shape, size_t dimension) {
    tensor *res = malloc(sizeof(tensor));
    if (!res) return NULL;

    size_t size = 1;
    for (size_t i = 0; i < dimension; i++) size *= shape[i];

    res->matrixs = malloc(sizeof(matrix *) * size);
    if (!res->matrixs) { free(res); return NULL; }

    res->size = size;
    res->dim = dimension;
    res->shape = shape;

    return res;
}


static double tensor_value(tensor *t, size_t *pos) {
    size_t index = 0;
    for (size_t d = 0; d < t->dim; d++)
        index = index * t->shape[d] + pos[d];

    matrix *m = t->matrixs[index];
    return m->values[pos[t->dim] * m->width + pos[t->dim + 1]];
}


// Même logique que print_array_rec, avec la forme complète (tensor + matrice)
static void print_tensor_rec(
    tensor *t,
    size_t *shape,
    size_t dimension,
    size_t *pos,
    size_t depth
) {
    size_t dim = shape[depth];
    int is_last_dim = (depth == dimension - 1);
    int truncate = dim > MAX_DIMENSION_PRINT;

    printf("[");
    for (size_t i = 0; i < dim; i++) {

        if (truncate && i == MAX_DIMENSION_PRINT / 2) {
            printf(is_last_dim ? " ... , " : " ...,\n");
            if (!is_last_dim) {
                for (size_t k = 0; k <= depth; k++) printf(" ");
            }
            i = dim - (MAX_DIMENSION_PRINT / 2);
            continue;
        }

        pos[depth] = i;

        if (is_last_dim) {
            printf("%*.2f", PRINT_DIGIT, tensor_value(t, pos));
        } else {
            print_tensor_rec(t, shape, dimension, pos, depth + 1);
        }

        if (i + 1 < dim) {
            printf(is_last_dim ? ", " : ",\n");
            if (!is_last_dim) {
                for (size_t k = 0; k <= depth; k++) printf(" ");
            }
        }
    }
    printf("]");
}


void print_tensor(tensor *t) {
    if (!t || !t->matrixs || t->size == 0) {
        printf("Tensor vide\n");
        return;
    }

    // Toutes les matrices doivent exister et avoir la même taille
    matrix *first = t->matrixs[0];
    if (!first) {
        printf("Tensor invalide\n");
        return;
    }
    for (size_t i = 0; i < t->size; i++) {
        matrix *m = t->matrixs[i];
        if (!m || m->width != first->width || m->height != first->height) {
            printf("Tensor invalide\n");
            return;
        }
    }

    // Forme complète : dimensions du tensor, puis (rows, cols)
    size_t full_dim = t->dim + 2;
    size_t *shape = malloc(sizeof(size_t) * full_dim);
    for (size_t d = 0; d < t->dim; d++) shape[d] = t->shape[d];
    shape[t->dim] = first->height;
    shape[t->dim + 1] = first->width;

    printf("Shape : (");
    for (size_t i = 0; i < full_dim; i++) {
        printf("%zu%s", shape[i], (i + 1 < full_dim) ? ", " : "");
    }
    printf(")\n");

    size_t *pos = calloc(full_dim, sizeof(size_t));
    print_tensor_rec(t, shape, full_dim, pos, 0);
    printf("\n");

    free(pos);
    free(shape);
}


void free_tensor(tensor *t) {
    for (size_t i = 0; i < t->size; i++) {
        free_matrix(t->matrixs[i]);
    }
    free(t->matrixs);
    free(t->shape);
    free(t);
}


static matrix **get_tensor_elt(tensor *t, size_t *pos) {
    size_t size = t->size;
    matrix **mat = t->matrixs;
    for (size_t d = 0; d < t->dim; d++) {
        size /= t->shape[d];
        mat = mat + (pos[d] * size);
    }
    return mat;
}


static void att_rec(tensor *res, array *a, size_t *pos, size_t depth) {
    size_t dim_size = res->shape[depth];
    int is_last_dim = (depth == res->dim - 1);

    for (size_t i = 0; i < dim_size; i++) {
        pos[depth] = i;

        if (is_last_dim) {
            // On crée la matrice pour les deux dernières dimensions de l'array 'a'
            size_t rows = a->shape[res->dim];
            size_t cols = a->shape[res->dim + 1];
            matrix *m = create_matrix(rows, cols);

            for (size_t r = 0; r < rows; r++) {
                for (size_t c = 0; c < cols; c++) {
                    size_t a_pos[a->dimension];
                    for(size_t d=0; d < res->dim; d++) a_pos[d] = pos[d];
                    a_pos[res->dim] = r;
                    a_pos[res->dim + 1] = c;
                    m->values[r * cols + c] = *get_array_elt(a, a_pos);
                }
            }
            *get_tensor_elt(res, pos) = m;
        } else {
            att_rec(res, a, pos, depth + 1);
        }
    }
}

tensor *array_to_tensor(array *a) {
    if (!a || !a->values) return NULL;
    if (a->dimension < 2) return NULL;

    tensor *t = malloc(sizeof(tensor));
    t->dim = a->dimension - 2;
    t->shape = copy_shape(a->shape, t->dim);

    t->size = 1;
    for (size_t i = 0; i < t->dim; i++) {
        t->size *= t->shape[i];
    }

    t->matrixs = malloc(sizeof(matrix *) * t->size);

    size_t *pos = calloc(t->dim, sizeof(size_t));
    att_rec(t, a, pos, 0);
    free(pos);

    return t;
}


static matrix *dense_forward(matrix *x, layer *l) {
    matrix *res = matrix_mul(x, l->data.dense.weights);
    if (!res) return NULL;

    matrix *b = l->data.dense.bias;
    for (size_t y = 0; y < res->height; y++)
        for (size_t c = 0; c < res->width; c++)
            *get_matrix_elt(res, c, y) += *get_matrix_elt(b, c, 0);

    return res;
}


static tensor *forward_layer(layer *l, tensor *input) {
    size_t *shape = copy_shape(input->shape, input->dim);
    tensor *res = create_tensor(shape, input->dim);

    for (size_t i = 0; i < input->size; i++)
        res->matrixs[i] = dense_forward(input->matrixs[i], l);

    return res;
}


tensor *forward_propagation(model *m, tensor *input) {
    
    tensor *last = forward_layer(m->layers[0], input);
    for (size_t i = 1; i < m->nb_layers; i++) {
        tensor *tmp = forward_layer(m->layers[i], last);
        free_tensor(last);
        last = tmp;
    }

    return last;
}
