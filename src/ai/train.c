#include <ai/train.h>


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

        printf("Loss : %.4f | Accuracy : %.4f\n", loss, accuracy);
    }

    return 0;
}
