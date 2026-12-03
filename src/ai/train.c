#include <ai/train.h>


static float compute_accuracy(model *m, matrix *y_true) {
    if (!m || !m->layers || !y_true) return -1.0;

    layer *out = m->layers[m->nb_layers - 1];
    if (!out->last_act) return -1.0;

    size_t n = out->last_act->width * out->last_act->height;
    if (y_true->width * y_true->height != n) return -1.0;

    // One output: a binary decision at 0.5. Several outputs: top-1, the
    // sample is right when its biggest output is a label (the first one on
    // a tie). Counting every output instead would give 25/26 to a model
    // that answers "no class" everywhere.
    size_t width = out->last_act->width;
    size_t height = out->last_act->height;
    float sum = 0.0;
    for (size_t r = 0; r < height; r++) {
        const float *a = out->last_act->values + r * width;
        const float *y = y_true->values + r * width;

        if (width == 1) {
            if ((a[0] > 0.5 && y[0] == 1.0) || (a[0] <= 0.5 && y[0] == 0.0))
                sum += 1.0;
            continue;
        }

        size_t best = 0;
        for (size_t i = 1; i < width; i++)
            if (a[i] > a[best]) best = i;
        if (y[best] == 1.0) sum += 1.0;
    }

    return sum / (float)height;
}


int back_propagation(model *m, matrix *y_true, matrix ***dW, matrix ***db) {
    if (!m || !m->layers || !y_true || !dW || !db) return 1;
    if (y_true->width != m->layers[m->nb_layers - 1]->last_act->width ||
        y_true->height != m->layers[m->nb_layers - 1]->last_act->height)
    return 1;

    layer *output_layer = m->layers[m->nb_layers - 1];
    if (m->loss == LOSS_BCE && output_layer->act != SIG) return 1;

    // SOFTMAX goes with CCE and only on the output layer: dZ = a - y holds
    // for that pair, and no other loss or layer knows its Jacobian.
    if ((m->loss == LOSS_CCE) != (output_layer->act == SOFTMAX)) return 1;
    for (size_t i = 0; i + 1 < m->nb_layers; i++)
        if (m->layers[i]->act == SOFTMAX) return 1;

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

    const float batch_size = (float)y_true->height;
    for (size_t i = m->nb_layers; i > 0; i--) {

        matrix *input_transpose = transpose(m->layers[i - 1]->last_in);
        matrix *weight_sum = matrix_mul(input_transpose, dZ);
        free_matrix(input_transpose);

        weight_grads[i - 1] = matrix_mul_scal(weight_sum, 1.0 / batch_size);
        free_matrix(weight_sum);

        bias_grads[i - 1] = create_matrix(dZ->width, 1);
        for (size_t x = 0; x < dZ->width; x++) {
            float sum = 0.0;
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


static int test_batch(
    model *m, matrix *X, matrix *y, float *loss, float *accuracy
) {
    if (!m || !X || !y) return 1;

    matrix *y_pred = forward_propagation(m, X);
    if (!y_pred) return 2;

    *loss = compute_loss(m, y);
    *accuracy = compute_accuracy(m, y);
    free_matrix(y_pred);

    return 0;
}


static int train_batch(
    model *m, matrix *X, matrix *y, float lr, float *loss, float *accuracy
) {
    if (!m || !X || !y || lr <= 0.0) return 1;

    int err;
    if ((err = test_batch(m, X, y, loss, accuracy))) return err;

    matrix **dW;
    matrix **db;

    if (back_propagation(m, y, &dW, &db)) return 3;

    if (update(m, dW, db, lr)) return 4;

    for (size_t y = 0; y < m->nb_layers; y++) {
        free_matrix(*(dW + y));
        free_matrix(*(db + y));
    }

    free(dW);
    free(db);

    return 0;
}


static void get_batch(
    dataset *d,
    matrix *X,
    matrix *y,
    size_t batch,
    size_t nb_batch,
    size_t batch_size
) {
    size_t start = batch * batch_size;
    X->width = d->X->width;
    X->height = ((batch != nb_batch - 1)
                        ? batch_size
                        : d->nb_sample - start);
    X->values = d->X->values + start * X->width;

    y->width = d->y->width;
    y->height = ((batch != nb_batch - 1)
                        ? batch_size
                        : d->nb_sample - start);
    y->values = d->y->values + start * y->width;
}


static void free_history(
    float **train_losses,
    float **train_accuracies,
    float **val_losses,
    float **val_accuracies
) {
    if (train_losses && *train_losses) {
        free(*train_losses);
        *train_losses = NULL;
    }
    if (train_accuracies && *train_accuracies) {
        free(*train_accuracies);
        *train_accuracies = NULL;
    }
    if (val_losses && *val_losses) {
        free(*val_losses);
        *val_losses = NULL;
    }
    if (val_accuracies && *val_accuracies) {
        free(*val_accuracies);
        *val_accuracies = NULL;
    }
}


int train(
    model *m,
    dataset *train,
    dataset *val,
    size_t epoch,
    float lr,
    size_t batch_size,
    float **train_losses,
    float **train_accuracies,
    float **val_losses,
    float **val_accuracies
) {
    if (!m || !train || epoch == 0 || lr <= 0.0) return 1;
    if (train->nb_sample == 0 || train->nb_sample > train->X->height) return 1;
    if (val && (val->nb_sample == 0 || val->nb_sample > val->X->height))
        return 1;
    if (!val) { val_losses = NULL; val_accuracies = NULL; }
    if (train_losses) *train_losses = calloc(epoch, sizeof(float));
    if (train_accuracies) *train_accuracies = calloc(epoch, sizeof(float));
    if (val_losses && val) *val_losses = calloc(epoch, sizeof(float));
    if (val_accuracies && val) *val_accuracies = calloc(epoch, sizeof(float));

    if (
        (train_losses && !*train_losses)
        || (train_accuracies && !*train_accuracies)
        || (val_losses && val && !*val_losses)
        || (val_accuracies && val && !*val_accuracies)
    ) {
        free_history(train_losses, train_accuracies,
                     val_losses, val_accuracies);
        return 5;
    }

    if (batch_size == 0
        || batch_size > train->nb_sample) batch_size = train->nb_sample;
    size_t nb_train_batch = (train->nb_sample + batch_size - 1) / batch_size;
    size_t nb_val_batch = (val)
                    ? (val->nb_sample + batch_size - 1) / batch_size
                    : 0;

    matrix X;
    matrix y;

    for (size_t i = 0; i < epoch; i++) {

        float train_loss = 0.0;
        float train_accuracy = 0.0;

        float val_loss = 0.0;
        float val_accuracy = 0.0;

        loader *l = start_loader(nb_train_batch);

        for (size_t j = 0; j < nb_train_batch; j++) {
            get_batch(train, &X, &y, j, nb_train_batch, batch_size);

            float loss;
            float accuracy;

            int err;
            if (
                (err = train_batch(m, &X, &y, lr, &loss, &accuracy))
            ) {
                free_history(train_losses, train_accuracies,
                             val_losses, val_accuracies);
                free(l);
                return err;
            }

            train_loss += loss * (float)X.height;
            train_accuracy += accuracy * (float)X.height;

            if (l) {
                update_loader(l, j + 1);
                display_loader(l);
            }
        }

        if (l) free(l);

        train_loss = train_loss / (float)train->nb_sample;
        train_accuracy = train_accuracy / (float)train->nb_sample;

        if (val) {

            loader *l = start_loader(nb_val_batch);

            for (size_t j = 0; j < nb_val_batch; j++) {
                get_batch(val, &X, &y, j, nb_val_batch, batch_size);

                float loss;
                float accuracy;

                int err;
                if (
                    (err = test_batch(m, &X, &y, &loss, &accuracy))
                ) {
                    free_history(train_losses, train_accuracies,
                                 val_losses, val_accuracies);
                    free(l);
                    return err;
                }

                val_loss += loss * (float)X.height;
                val_accuracy += accuracy * (float)X.height;

                if (l) {
                    update_loader(l, j + 1);
                    display_loader(l);
                }
            }

            if (l) free(l);

            val_loss = val_loss / (float)val->nb_sample;
            val_accuracy = val_accuracy / (float)val->nb_sample;

        }

        if (train_losses) (*train_losses)[i] = train_loss;
        if (train_accuracies) (*train_accuracies)[i] = train_accuracy;
        if (val_losses) (*val_losses)[i] = val_loss;
        if (val_accuracies) (*val_accuracies)[i] = val_accuracy;

        printf("\r\033[KTrain loss : %.4f | Train acc : %.4f",
               train_loss,
               train_accuracy);

        if (!val)
            printf(" | Learning rate : %.4f\n", lr);
        else {
            printf(" | Test loss : %.4f | Test acc : %.4f \
                    | Learning rate : %.4f\n",
                   val_loss,
                   val_accuracy,
                   lr);
        }
        lr = lr * 0.95;
    }

    return 0;
}
