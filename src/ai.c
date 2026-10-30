#include "../include/ai.h"


// ----------------------------------------------------------------------------
// Create
// ----------------------------------------------------------------------------
layer* create_dense_layer(size_t units, activation_function activation) {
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


model *create_model(size_t input_width, size_t input_height, loss_function loss) {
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
void destroy_layer(layer *l) {
    if (!l) return;
    if (l->weights) free_matrix(l->weights);
    if (l->bias) free_matrix(l->bias);
    if (l->last_in) free_matrix(l->last_in);
    if (l->last_z) free_matrix(l->last_z);
    if (l->last_act) free_matrix(l->last_act);
    free(l);
}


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
static int init_dense_layer(layer *l) {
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


int init_model(model *m) {
    if (!m || m->nb_layers == 0) return 1;
    size_t input_width = m->input_width;
    size_t input_height = m->input_height;

    for (size_t i = 0; i < m->nb_layers; i++) {
        layer *l = m->layers[i];

        l->input_width = input_width;
        l->input_height = input_height;

        if (init_dense_layer(l)) return 2;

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
    snprintf(buff, 256, "(%lu, %lu)", (unsigned long)m->input_width, (unsigned long)m->input_height);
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
// Activations
// ----------------------------------------------------------------------------
static double ReLu(double x) {
    if (x > 0) return x;
    else return 0;
}


static double sigmoid(double x) {
    return 1.0 / (1.0 + exp(-x));
}


// ----------------------------------------------------------------------------
// Forward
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

    if (l->last_z) free_matrix(l->last_z);
    l->last_z = copy_matrix(res);

    if (l->act == RELU) matrix_map(res, ReLu);
    else if (l->act == SIG) matrix_map(res, sigmoid);
    free_matrix(tmp);
    
    if (l->last_act) free_matrix(l->last_act);
    l->last_act = copy_matrix(res);

    return res;
}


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


static void apply_activation_derivative(layer *l, matrix *dZ) {
    if (l->act == NONE || !l->last_z) return;

    for (size_t y = 0; y < dZ->height; y++) {
        for (size_t x = 0; x < dZ->width; x++) {
            double z = *get_matrix_elt(l->last_z, x, y);
            double d = (l->act == RELU) ? ReLu_derivate(z) : sigmoid_derivate(z);
            *get_matrix_elt(dZ, x, y) *= d;
        }
    }
}


double activation_derivative(activation_function act, double z) {
    if (act == RELU) return ReLu_derivate(z);
    if (act == SIG) return sigmoid_derivate(z);
    return 1.0;
}


int back_propagation(model *m, matrix *y_true, matrix ***dW, matrix ***db) {
    if (!m || !m->layers || !y_true || !dW || !db) return 1;
    if (y_true->width != m->layers[m->nb_layers - 1]->last_act->width ||
        y_true->height != m->layers[m->nb_layers - 1]->last_act->height)
    return 1;

    layer *output_layer = m->layers[m->nb_layers - 1];
    if (m->loss == LOSS_BCE && output_layer->act != SIG) return 1;

    matrix **weight_grads = calloc(m->nb_layers, sizeof(matrix *));
    matrix **bias_grads = calloc(m->nb_layers, sizeof(matrix *));

    if (!weight_grads || !bias_grads) {
        free(weight_grads);
        free(bias_grads);
        return 2;
    }

    matrix *dZ = create_matrix(y_true->width, y_true->height);
    if (!dZ) {
        free(weight_grads);
        free(bias_grads);
        return 2;
    }
    loss_derivative(m, y_true, dZ);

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

        if (i > 1) {
            matrix *weights_transpose = transpose(m->layers[i - 1]->weights);
            matrix *previous_dZ = matrix_mul(dZ, weights_transpose);
            free_matrix(weights_transpose);
            apply_activation_derivative(m->layers[i - 2], previous_dZ);
            free_matrix(dZ);
            dZ = previous_dZ;
        }
    }

    free_matrix(dZ);
    *dW = weight_grads;
    *db = bias_grads;
    return 0;
}


int update(model *m, matrix **dW, matrix **db, double learning_rate) {
    if (!m || !dW || !db || learning_rate <= 0) return 1;
    matrix *tmp;
    matrix *neg;
    for (size_t l = 0; l < m->nb_layers; l++) {
        if (!dW[l] || !db[l]) return 1;

        tmp = m->layers[l]->weights;
        neg = matrix_mul_scal(dW[l], -1.0 * learning_rate);
        m->layers[l]->weights = matrix_add(tmp, neg);

        free_matrix(tmp);
        free_matrix(neg);

        tmp = m->layers[l]->bias;
        neg = matrix_mul_scal(db[l], -1.0 * learning_rate);
        m->layers[l]->bias = matrix_add(tmp, neg);

        free_matrix(tmp);
        free_matrix(neg);
    }

    return 0;
}


static double compute_accuracy(model *m, matrix *y_true) {
    if (!m || !m->layers || !y_true) return -1.0;

    layer *out = m->layers[m->nb_layers - 1];
    if (!out->last_act) return -1.0;

    size_t n = out->last_act->width * out->last_act->height;
    if (y_true->width * y_true->height != n) return -1.0;

    double sum = 0.0;
    for (size_t i = 0; i < n; i++) {
        if (
            m->layers[m->nb_layers-1]->last_act->values[i] > 0.5
            && y_true->values[i] == 1.0
        ) sum += 1.0;
        if (
            m->layers[m->nb_layers-1]->last_act->values[i] <= 0.5
            && y_true->values[i] == 0.0
        ) sum += 1.0;
    }

    return sum / (double)n;
}


int train(
    model *m,
    matrix *X,
    matrix *y_true,
    size_t epoch,
    double lr,
    double **losses,
    double **accuracies
) {
    if (!m || !X || !y_true || epoch == 0 || lr <= 0.0) return 1;
    if (losses) *losses = calloc(epoch, sizeof(double));
    if (accuracies) *accuracies = calloc(epoch, sizeof(double));

    double loss;
    double accuracy;

    for (size_t i = 0; i < epoch; i++) {
        matrix *y_pred = forward_propagation(m, X);
        if (!y_pred) return 2;

        loss = compute_loss(m, y_true);
        accuracy = compute_accuracy(m, y_true);

        if (losses) (*losses)[i] = loss;
        if (accuracies) (*accuracies)[i] = accuracy;

        matrix **dW;
        matrix **db;

        if (back_propagation(m, y_true, &dW, &db)) return 3;

        if (update(m, dW, db, lr)) return 4;

        for (size_t y = 0; y < m->nb_layers; y++) {
            free_matrix(*(dW + y));
            free_matrix(*(db + y));
        }

        free(dW);
        free(db);
        free_matrix(y_pred);

        printf("\rLoss : %.4f | Accuracy : %.4f   ", loss, accuracy);
        fflush(stdout);
    }
    printf("\n");

    return 0;
}


int main(void) {
    model *m = create_model(2, 4, LOSS_BCE);
    layer *l1 = create_dense_layer(16, RELU);
    layer *l2 = create_dense_layer(1, SIG);

    size_t epoch = 30;
    double lr = 1;

    add_layer(m, l1);
    add_layer(m, l2);
    init_model(m);

    matrix *X = create_matrix(2, 4);
    *get_matrix_elt(X, 0, 0) = 0;
    *get_matrix_elt(X, 1, 0) = 0;
    *get_matrix_elt(X, 0, 1) = 0;
    *get_matrix_elt(X, 1, 1) = 1;
    *get_matrix_elt(X, 0, 2) = 1;
    *get_matrix_elt(X, 1, 2) = 0;
    *get_matrix_elt(X, 0, 3) = 1;
    *get_matrix_elt(X, 1, 3) = 1;

    matrix *y_true = create_matrix(1, 4);
    *get_matrix_elt(y_true, 0, 0) = 1;
    *get_matrix_elt(y_true, 0, 1) = 0;
    *get_matrix_elt(y_true, 0, 2) = 0;
    *get_matrix_elt(y_true, 0, 3) = 1;

    double *losses;
    double *accuracies;

    train(m, X, y_true, epoch, lr, &losses, &accuracies);

    destroy_model(m);
    free_matrix(X);
    free_matrix(y_true);
    free(losses);
    free(accuracies);

    return 0;
}