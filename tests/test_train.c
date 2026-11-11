#include <ai/train.h>

#include "check.h"

static int near(float a, float b) {
    return fabs(a - b) < 1e-9;
}

// Tolerance for values computed in float and averaged over batches.
static int close_to(float a, float b) {
    return fabs(a - b) < 1e-4;
}

static matrix *from_values(size_t width, size_t height, const float *v) {
    matrix *m = create_matrix(width, height);
    memcpy(m->values, v, sizeof(float) * width * height);
    return m;
}

// 2 inputs -> 2 RELU units -> 1 linear unit, with hand-picked parameters:
//   layer 0: W = [[1, 2], [3, 4]], b = [1, -1]
//   layer 1: W = [[1], [1]],       b = [0]
static model *known_model(loss_function loss) {
    model *m = create_model(2, 2, loss);
    add_layer(m, create_layer(2, RELU));
    add_layer(m, create_layer(1, NONE));
    init_model(m);

    float w0[] = {1, 2, 3, 4};
    memcpy(m->layers[0]->weights->values, w0, sizeof w0);
    m->layers[0]->bias->values[0] = 1;
    m->layers[0]->bias->values[1] = -1;

    m->layers[1]->weights->values[0] = 1;
    m->layers[1]->weights->values[1] = 1;
    m->layers[1]->bias->values[0] = 0;
    return m;
}

// Samples [1, 1] and [0, -1]: the model above predicts 10 and 0.
static matrix *known_input(void) {
    float x[] = {1, 1, 0, -1};
    return from_values(2, 2, x);
}

static void free_grads(model *m, matrix **dW, matrix **db) {
    for (size_t l = 0; l < m->nb_layers; l++) {
        free_matrix(dW[l]);
        free_matrix(db[l]);
    }
    free(dW);
    free(db);
}

// back_propagation of a 2 -> 4 -> 3 model on 2 samples, to look at what the
// loss / activation pairings allow. Returns its status.
static int back_prop_status(loss_function loss, activation_function hidden,
                            activation_function out) {
    model *m = create_model(2, 2, loss);
    add_layer(m, create_layer(4, hidden));
    add_layer(m, create_layer(3, out));
    init_model(m);

    float xv[] = {1, 0, 0, 1};
    float yv[] = {1, 0, 0, 0, 1, 0};
    matrix *x = from_values(2, 2, xv);
    matrix *y = from_values(3, 2, yv);
    free_matrix(forward_propagation(m, x));

    matrix **dW;
    matrix **db;
    int err = back_propagation(m, y, &dW, &db);
    if (!err) free_grads(m, dW, db);

    free_matrix(x);
    free_matrix(y);
    destroy_model(m);
    return err;
}

static void test_back_propagation_pairings(void) {
    CHECK_EQ(back_prop_status(LOSS_CCE, RELU, SOFTMAX), 0);
    CHECK_EQ(back_prop_status(LOSS_BCE, RELU, SIG), 0);
    CHECK_EQ(back_prop_status(LOSS_MSE, RELU, NONE), 0);

    // CCE needs a SOFTMAX output layer.
    CHECK_EQ(back_prop_status(LOSS_CCE, RELU, SIG), 1);
    CHECK_EQ(back_prop_status(LOSS_CCE, RELU, NONE), 1);

    // SOFTMAX needs CCE: dZ = a - y only holds for that pair.
    CHECK_EQ(back_prop_status(LOSS_BCE, RELU, SOFTMAX), 1);
    CHECK_EQ(back_prop_status(LOSS_MSE, RELU, SOFTMAX), 1);

    // SOFTMAX is not supported inside the network.
    CHECK_EQ(back_prop_status(LOSS_CCE, SOFTMAX, SOFTMAX), 1);
}

static void test_back_propagation_invalid(void) {
    model *m = known_model(LOSS_MSE);
    matrix *x = known_input();
    float yv[] = {1, 0};
    matrix *y = from_values(1, 2, yv);
    matrix **dW;
    matrix **db;

    CHECK_EQ(back_propagation(NULL, y, &dW, &db), 1);
    CHECK_EQ(back_propagation(m, NULL, &dW, &db), 1);
    CHECK_EQ(back_propagation(m, y, NULL, &db), 1);
    CHECK_EQ(back_propagation(m, y, &dW, NULL), 1);

    free_matrix(forward_propagation(m, x));

    // Expected values with the wrong shape.
    matrix *wrong = create_matrix(2, 2);
    CHECK_EQ(back_propagation(m, wrong, &dW, &db), 1);
    free_matrix(wrong);

    destroy_model(m);

    // BCE needs a sigmoid output layer.
    m = known_model(LOSS_BCE);
    free_matrix(forward_propagation(m, x));
    CHECK_EQ(back_propagation(m, y, &dW, &db), 1);
    destroy_model(m);

    free_matrix(x);
    free_matrix(y);
}

// One linear unit, W = [[1], [2]], b = [0], two samples [3, 4] and [1, 0]:
//   predictions are 11 and 1, expected 10 and 0, so with MSE
//   dZ = 2 * (a - y) = [2, 2] and, averaged over the 2 samples,
//   dW = X^T * dZ / 2 = [4, 4] and db = (2 + 2) / 2 = 2.
static void test_back_propagation_values(void) {
    model *m = create_model(2, 2, LOSS_MSE);
    add_layer(m, create_layer(1, NONE));
    init_model(m);
    m->layers[0]->weights->values[0] = 1;
    m->layers[0]->weights->values[1] = 2;
    m->layers[0]->bias->values[0] = 0;

    float xv[] = {3, 4, 1, 0};
    float yv[] = {10, 0};
    matrix *x = from_values(2, 2, xv);
    matrix *y = from_values(1, 2, yv);
    free_matrix(forward_propagation(m, x));

    matrix **dW;
    matrix **db;
    CHECK_EQ(back_propagation(m, y, &dW, &db), 0);
    CHECK_EQ(dW[0]->width, 1);
    CHECK_EQ(dW[0]->height, 2);
    CHECK_EQ(db[0]->width, 1);
    CHECK_EQ(db[0]->height, 1);
    CHECK(near(dW[0]->values[0], 4.0));
    CHECK(near(dW[0]->values[1], 4.0));
    CHECK(near(db[0]->values[0], 2.0));

    free_grads(m, dW, db);
    free_matrix(x);
    free_matrix(y);
    destroy_model(m);
}

static float loss_of(model *m, matrix *x, matrix *y) {
    free_matrix(forward_propagation(m, x));
    return compute_loss(m, y);
}

// Compare the analytic gradients with central finite differences. The loss
// is a float: its rounding (about 1e-7) divided by 2 * eps is the noise of
// the estimate, so a loss of about 1 needs a bigger step, and a looser
// tolerance, than a loss close to 0.
static void check_param(model *m, matrix *x, matrix *y, float *p,
                        float analytic, float eps, float tolerance) {
    float old = *p;

    *p = old + eps;
    float plus = loss_of(m, x, y);
    *p = old - eps;
    float minus = loss_of(m, x, y);
    *p = old;

    CHECK(fabs((plus - minus) / (2.0 * eps) - analytic) < tolerance);
}

static void check_gradients(model *m, matrix *x, matrix *y,
                            float eps, float tolerance) {
    free_matrix(forward_propagation(m, x));
    matrix **dW;
    matrix **db;
    CHECK_EQ(back_propagation(m, y, &dW, &db), 0);

    for (size_t l = 0; l < m->nb_layers; l++) {
        matrix *w = m->layers[l]->weights;
        matrix *b = m->layers[l]->bias;

        CHECK_EQ(dW[l]->width, w->width);
        CHECK_EQ(dW[l]->height, w->height);
        CHECK_EQ(db[l]->width, b->width);
        CHECK_EQ(db[l]->height, 1);

        for (size_t i = 0; i < w->width * w->height; i++)
            check_param(m, x, y, w->values + i, dW[l]->values[i],
                        eps, tolerance);
        for (size_t i = 0; i < b->width; i++)
            check_param(m, x, y, b->values + i, db[l]->values[i],
                        eps, tolerance);
    }

    free_grads(m, dW, db);
}

static void test_gradients(loss_function loss) {
    srand(7);
    model *m = create_model(3, 4, loss);
    add_layer(m, create_layer(5, RELU));
    add_layer(m, create_layer(4, RELU));
    add_layer(m, create_layer(1, SIG));
    init_model(m);

    matrix *x = create_matrix(3, 4);
    for (size_t i = 0; i < 12; i++) x->values[i] = get_random(1.0);
    float yv[] = {1, 0, 1, 0};
    matrix *y = from_values(1, 4, yv);

    check_gradients(m, x, y, 1e-5, 1e-6);

    free_matrix(x);
    free_matrix(y);
    destroy_model(m);
}

// Softmax output with CCE: 4 samples, 3 classes, one-hot labels.
static void test_gradients_cce(void) {
    srand(7);
    model *m = create_model(3, 4, LOSS_CCE);
    add_layer(m, create_layer(5, RELU));
    add_layer(m, create_layer(3, SOFTMAX));
    init_model(m);

    matrix *x = create_matrix(3, 4);
    for (size_t i = 0; i < 12; i++) x->values[i] = get_random(1.0);
    float yv[] = {1, 0, 0, 0, 1, 0, 0, 0, 1, 0, 1, 0};
    matrix *y = from_values(3, 4, yv);

    // The loss is about 1.2 here (a sum over the classes): step 1e-3 gives
    // a noise of about 1e-4, a missing factor would show by 1e-2 or more.
    check_gradients(m, x, y, 1e-3, 5e-4);

    free_matrix(x);
    free_matrix(y);
    destroy_model(m);
}

// A dataset that owns x and y: free_dataset frees both.
static dataset *make_dataset(matrix *x, matrix *y) {
    dataset *d = malloc(sizeof(dataset));
    d->X = x;
    d->y = y;
    d->nb_sample = x->height;
    return d;
}

// train() without histories.
static int run(model *m, dataset *tr, dataset *val, size_t epochs, float lr,
               size_t batch_size) {
    return train(m, tr, val, epochs, lr, batch_size, NULL, NULL, NULL, NULL);
}

// XNOR on 2 inputs, the same problem as ai_xnor.
static dataset *xnor_dataset(void) {
    float xv[] = {0, 0, 0, 1, 1, 0, 1, 1};
    float yv[] = {1, 0, 0, 1};
    return make_dataset(from_values(2, 4, xv), from_values(1, 4, yv));
}

static model *xnor_model(activation_function out, dataset **d) {
    srand(42);
    model *m = create_model(2, 4, LOSS_BCE);
    add_layer(m, create_layer(16, RELU));
    add_layer(m, create_layer(1, out));
    init_model(m);

    *d = xnor_dataset();
    return m;
}

static void test_train_invalid(void) {
    dataset *d;
    model *m = xnor_model(SIG, &d);

    CHECK_EQ(run(NULL, d, NULL, 1, 0.1, 0), 1);
    CHECK_EQ(run(m, NULL, NULL, 1, 0.1, 0), 1);
    CHECK_EQ(run(m, d, NULL, 0, 0.1, 0), 1);
    CHECK_EQ(run(m, d, NULL, 1, 0.0, 0), 1);
    CHECK_EQ(run(m, d, NULL, 1, -1.0, 0), 1);

    // No sample, or more samples announced than rows stored.
    dataset empty = {.X = d->X, .y = d->y, .nb_sample = 0};
    dataset skew = {.X = d->X, .y = d->y, .nb_sample = 5};
    CHECK_EQ(run(m, &empty, NULL, 1, 0.1, 0), 1);
    CHECK_EQ(run(m, &skew, NULL, 1, 0.1, 0), 1);
    CHECK_EQ(run(m, d, &empty, 1, 0.1, 0), 1);
    CHECK_EQ(run(m, d, &skew, 1, 0.1, 0), 1);

    // Inputs with the wrong width: forward propagation fails, on the train
    // set or on the validation set.
    dataset *bad = make_dataset(matrix_fill(3, 4, 0), matrix_fill(1, 4, 0));
    CHECK_EQ(run(m, bad, NULL, 1, 0.1, 0), 2);
    CHECK_EQ(run(m, d, bad, 1, 0.1, 0), 2);

    // On error the histories are freed and set to NULL.
    float *tl = NULL;
    float *ta = NULL;
    float *vl = NULL;
    float *va = NULL;
    CHECK_EQ(train(m, d, bad, 2, 0.1, 0, &tl, &ta, &vl, &va), 2);
    CHECK(tl == NULL && ta == NULL && vl == NULL && va == NULL);

    free_dataset(bad);
    destroy_model(m);
    free_dataset(d);

    // BCE with a non sigmoid output: back propagation fails.
    m = xnor_model(NONE, &d);
    CHECK_EQ(run(m, d, NULL, 1, 0.1, 0), 3);
    CHECK_EQ(train(m, d, NULL, 2, 0.1, 0, &tl, &ta, &vl, &va), 3);
    CHECK(tl == NULL && ta == NULL && vl == NULL && va == NULL);
    destroy_model(m);
    free_dataset(d);
}

static void test_train(void) {
    dataset *d;
    model *m = xnor_model(SIG, &d);
    const size_t epochs = 100;
    float *losses = NULL;
    float *accuracies = NULL;

    CHECK_EQ(train(m, d, NULL, epochs, 1.0, 0,
                   &losses, &accuracies, NULL, NULL), 0);
    CHECK(losses != NULL);
    CHECK(accuracies != NULL);

    // The first entry is the loss before any update, the model must learn.
    if (losses && accuracies) {
        CHECK(losses[epochs - 1] < losses[0]);
        CHECK(losses[epochs - 1] < 0.69);
        for (size_t i = 0; i < epochs; i++) {
            CHECK(losses[i] >= 0.0);
            CHECK(accuracies[i] >= 0.0 && accuracies[i] <= 1.0);
        }
    }

    // Histories are optional.
    CHECK_EQ(run(m, d, NULL, 1, 1.0, 0), 0);

    free(losses);
    free(accuracies);
    free_dataset(d);
    destroy_model(m);
}

// The model must also learn with batches smaller than the dataset, and with
// a validation set (the same 4 samples here). A learning rate of 1 is too
// big for batches of 1 or 3 samples on XNOR (it gets stuck), those sizes are
// checked on exact values by test_train_history and test_train_steps.
static void test_train_batches(void) {
    const size_t sizes[] = {2, 100};
    const size_t epochs = 150;

    for (size_t s = 0; s < sizeof sizes / sizeof *sizes; s++) {
        dataset *d;
        model *m = xnor_model(SIG, &d);
        dataset *val = xnor_dataset();
        float *tl = NULL;
        float *vl = NULL;

        CHECK_EQ(train(m, d, val, epochs, 1.0, sizes[s],
                       &tl, NULL, &vl, NULL), 0);
        CHECK(tl != NULL);
        CHECK(vl != NULL);
        if (tl && vl) {
            CHECK(tl[epochs - 1] < tl[0]);
            CHECK(tl[epochs - 1] < 0.69);
            CHECK(vl[epochs - 1] < 0.69);
        }

        free(tl);
        free(vl);
        free_dataset(d);
        free_dataset(val);
        destroy_model(m);
    }
}

// With a tiny learning rate the model does not move: the histories can be
// compared with hand-computed values. The model predicts 10 for the sample
// [1, 1] and 0 for [0, -1].
static void check_history(dataset *tr, dataset *val, size_t batch_size,
                          float loss, float acc, float vloss, float vacc) {
    model *m = known_model(LOSS_MSE);
    float *tl = NULL;
    float *ta = NULL;
    float *vl = NULL;
    float *va = NULL;

    int err = train(m, tr, val, 2, 1e-12, batch_size, &tl, &ta, &vl, &va);
    CHECK_EQ(err, 0);

    if (!err) {
        for (size_t i = 0; i < 2; i++) {
            CHECK(close_to(tl[i], loss));
            CHECK(close_to(ta[i], acc));
            if (val) {
                CHECK(close_to(vl[i], vloss));
                CHECK(close_to(va[i], vacc));
            }
        }
        // No validation set: its histories are left alone.
        if (!val) CHECK(vl == NULL && va == NULL);
    }

    free(tl);
    free(ta);
    free(vl);
    free(va);
    destroy_model(m);
}

static void test_train_history(void) {
    float xv[] = {1, 1, 0, -1, 1, 1};

    // Labels 1, 0, 0: squared errors 81, 0 and 100, the last sample is
    // wrong. MSE = 181 / 3, accuracy 2 / 3.
    float yv[] = {1, 0, 0};
    dataset *tr = make_dataset(from_values(2, 3, xv), from_values(1, 3, yv));

    // Validation set of another size (4 samples, the 4th is [0, -1] again),
    // so that a mix-up with the train size shows. Labels 0, 1, 1, 0:
    // squared errors 100, 1, 81 and 0, the last two are right.
    // MSE = 182 / 4, accuracy 2 / 4.
    float vx[] = {1, 1, 0, -1, 1, 1, 0, -1};
    float vv[] = {0, 1, 1, 0};
    dataset *val = make_dataset(from_values(2, 4, vx), from_values(1, 4, vv));

    // Full batch: 0 means everything, a batch as big as the dataset or
    // bigger is the same, and 3 samples are 3 batches of 1 or 2 batches
    // (2 and 1). Batches count for their size, so all the runs agree.
    const size_t sizes[] = {0, 3, 100, 1, 2};
    for (size_t s = 0; s < sizeof sizes / sizeof *sizes; s++) {
        check_history(tr, NULL, sizes[s], 181.0 / 3, 2.0 / 3, 0, 0);
        check_history(tr, val, sizes[s], 181.0 / 3, 2.0 / 3, 182.0 / 4,
                      2.0 / 4);
    }

    free_dataset(tr);
    free_dataset(val);
}

static int same_params(model *a, model *b) {
    for (size_t l = 0; l < a->nb_layers; l++) {
        matrix *wa = a->layers[l]->weights;
        matrix *wb = b->layers[l]->weights;
        matrix *ba = a->layers[l]->bias;
        matrix *bb = b->layers[l]->bias;

        for (size_t i = 0; i < wa->width * wa->height; i++)
            if (fabs(wa->values[i] - wb->values[i]) > 1e-6) return 0;
        for (size_t i = 0; i < ba->width; i++)
            if (fabs(ba->values[i] - bb->values[i]) > 1e-6) return 0;
    }
    return 1;
}

static void manual_step(model *m, matrix *x, matrix *y, float lr) {
    free_matrix(forward_propagation(m, x));

    matrix **dW;
    matrix **db;
    if (back_propagation(m, y, &dW, &db)) {
        CHECK(0);
        return;
    }
    CHECK_EQ(update(m, dW, db, lr), 0);
    free_grads(m, dW, db);
}

// One epoch with batches of 2 on 3 samples is two plain gradient steps, on
// rows 0-1 and then on row 2. train() does not shuffle: the order is the
// dataset's.
static void test_train_steps(void) {
    float xv[] = {1, 1, 0, -1, 2, 1};
    float yv[] = {1, 0, 5};
    const float lr = 0.01;

    dataset *d = make_dataset(from_values(2, 3, xv), from_values(1, 3, yv));
    model *a = known_model(LOSS_MSE);
    CHECK_EQ(run(a, d, NULL, 1, lr, 2), 0);

    model *b = known_model(LOSS_MSE);
    matrix *x01 = from_values(2, 2, xv);
    matrix *y01 = from_values(1, 2, yv);
    matrix *x2 = from_values(2, 1, xv + 4);
    matrix *y2 = from_values(1, 1, yv + 2);
    manual_step(b, x01, y01, lr);
    manual_step(b, x2, y2, lr);

    // The same steps give the same model, and the model did move.
    model *untouched = known_model(LOSS_MSE);
    CHECK(same_params(a, b));
    CHECK(!same_params(a, untouched));

    free_matrix(x01);
    free_matrix(y01);
    free_matrix(x2);
    free_matrix(y2);
    destroy_model(untouched);
    destroy_model(a);
    destroy_model(b);
    free_dataset(d);
}

// 2 inputs -> 3 SOFTMAX units with CCE, W = [[1, 0, 0], [0, 1, 0]] and
// b = 0, so z = [x0, x1, 0].
static model *softmax_model(void) {
    model *m = create_model(2, 4, LOSS_CCE);
    add_layer(m, create_layer(3, SOFTMAX));
    init_model(m);

    float w[] = {1, 0, 0, 0, 1, 0};
    memcpy(m->layers[0]->weights->values, w, sizeof w);
    return m;
}

// Cross entropy of one sample, from its z: ln(sum exp(z)) - z[label].
static double cross_entropy(double z0, double z1, double z2, int label) {
    double z[] = {z0, z1, z2};
    return log(exp(z0) + exp(z1) + exp(z2)) - z[label];
}

// The four samples as [x0, x1] -> z = [x0, x1, 0] -> predicted class:
//   [2, 0]   -> z = [2, 0, 0]    -> 0
//   [0, 3]   -> z = [0, 3, 0]    -> 1
//   [1, 2]   -> z = [1, 2, 0]    -> 1
//   [-1, -2] -> z = [-1, -2, 0]  -> 2
static const float TOP1_X[] = {2, 0, 0, 3, 1, 2, -1, -2};

// A dataset on those samples, one-hot labels from the classes given.
static dataset *top1_dataset(size_t n, const int *classes) {
    float y[12] = {0};
    for (size_t i = 0; i < n; i++) y[i * 3 + (size_t)classes[i]] = 1;
    return make_dataset(from_values(2, n, TOP1_X), from_values(3, n, y));
}

// Top-1 accuracy and CCE history, with a model that does not move (tiny
// learning rate). Labels 0, 1, 0, 2 against the predictions 0, 1, 1, 2: the
// third sample is the only mistake, the accuracy is 3 / 4. A 0.5 threshold
// on each output would not tell: every sample would score at least 1 / 3,
// and 2 / 3 for an answer that picks no class at all.
static void test_train_top1(void) {
    const int labels[] = {0, 1, 0, 2};
    const double loss = (cross_entropy(2, 0, 0, 0) + cross_entropy(0, 3, 0, 1)
                         + cross_entropy(1, 2, 0, 0)
                         + cross_entropy(-1, -2, 0, 2)) / 4.0;
    dataset *tr = top1_dataset(4, labels);

    // Validation set of 2 samples (the first two, both right), so that a
    // mix-up with the train size shows.
    dataset *val = top1_dataset(2, labels);
    const double vloss = (cross_entropy(2, 0, 0, 0)
                          + cross_entropy(0, 3, 0, 1)) / 2.0;

    // Batches of every shape, partial last batch included.
    const size_t sizes[] = {0, 4, 100, 1, 3, 2};
    for (size_t s = 0; s < sizeof sizes / sizeof *sizes; s++) {
        model *m = softmax_model();
        float *tl = NULL;
        float *ta = NULL;
        float *vl = NULL;
        float *va = NULL;

        int err = train(m, tr, val, 2, 1e-12, sizes[s], &tl, &ta, &vl, &va);
        CHECK_EQ(err, 0);
        if (!err) {
            for (size_t i = 0; i < 2; i++) {
                CHECK(close_to(tl[i], loss));
                CHECK(close_to(ta[i], 3.0 / 4.0));
                CHECK(close_to(vl[i], vloss));
                CHECK(close_to(va[i], 1.0));
            }
        }

        free(tl);
        free(ta);
        free(vl);
        free(va);
        destroy_model(m);
    }

    free_dataset(tr);
    free_dataset(val);
}

// A softmax model learns a separable problem, from a random init, with the
// full batch and with batches of 2.
static void test_train_softmax(void) {
    const int labels[] = {0, 1, 1, 2};
    const size_t sizes[] = {0, 2};
    const size_t epochs = 300;

    for (size_t s = 0; s < sizeof sizes / sizeof *sizes; s++) {
        srand(42);
        model *m = create_model(2, 4, LOSS_CCE);
        add_layer(m, create_layer(3, SOFTMAX));
        init_model(m);
        dataset *d = top1_dataset(4, labels);
        float *tl = NULL;
        float *ta = NULL;

        CHECK_EQ(train(m, d, NULL, epochs, 0.5, sizes[s],
                       &tl, &ta, NULL, NULL), 0);
        CHECK(tl != NULL);
        CHECK(ta != NULL);
        if (tl && ta) {
            CHECK(tl[epochs - 1] < tl[0]);
            CHECK(tl[epochs - 1] < 0.5);
            CHECK(close_to(ta[epochs - 1], 1.0));
        }

        free(tl);
        free(ta);
        free_dataset(d);
        destroy_model(m);
    }
}

int main(void) {
    printf("Running train tests...\n");

    test_back_propagation_pairings();
    test_back_propagation_invalid();
    test_back_propagation_values();
    test_gradients(LOSS_BCE);
    test_gradients(LOSS_MSE);
    test_gradients_cce();
    test_train_invalid();
    test_train();
    test_train_batches();
    test_train_history();
    test_train_steps();
    test_train_top1();
    test_train_softmax();

    printf(check_failures ? "train tests FAILED\n"
                          : "All train tests passed\n");
    return CHECK_SUMMARY();
}
