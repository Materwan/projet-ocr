#include <ai/ai.h>


int ai_xnor(void) {
    model *m = create_model(2, 4, LOSS_BCE);
    layer *l1 = create_layer(16, RELU);
    layer *l2 = create_layer(1, SIG);

    size_t epoch = 30;
    float lr = 1;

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

    matrix *y = create_matrix(1, 4);
    *get_matrix_elt(y, 0, 0) = 1;
    *get_matrix_elt(y, 0, 1) = 0;
    *get_matrix_elt(y, 0, 2) = 0;
    *get_matrix_elt(y, 0, 3) = 1;

    dataset *d = malloc(sizeof(dataset));
    d->nb_sample = 4;
    d->X = X;
    d->y = y;

    train(m, d, NULL, epoch, lr, 4, NULL, NULL, NULL, NULL);

    destroy_model(m);
    free_matrix(X);
    free_matrix(y);
    free(d);

    return 0;
}


int ai_train(void) {
    // Tuned on a 80/20 split. Capitals only, without the symbol fonts: val
    // 0.952, train 0.999.
    // Wider (1024,512) or deeper (3 hidden) nets gain nothing; past ~15
    // epochs only train accuracy rises.
    size_t batch_size = 128;
    model *m = create_model(28 * 28, batch_size, LOSS_CCE);
    layer *l1 = create_layer(512, RELU);
    layer *l2 = create_layer(256, RELU);
    layer *l3 = create_layer(26, SOFTMAX);

    size_t epoch = 15;
    float lr = 0.5;

    add_layer(m, l1);
    add_layer(m, l2);
    add_layer(m, l3);
    init_model(m);

    dataset *d = load_dataset("./dataset");
    if (!d) { destroy_model(m); return 1; }
    dataset *train_ds;
    dataset *val_ds;
    shuffle_dataset(d);
    split_dataset(d, 0.8, &train_ds, &val_ds);
    free_dataset(d);

    int err;
    if ((err = train(m, train_ds, val_ds, epoch, lr, batch_size,
                     NULL, NULL, NULL, NULL)) != 0) {
        destroy_model(m);
        free_dataset(train_ds);
        free_dataset(val_ds);
        return err;
    }

    save_model(m, "./model");

    destroy_model(m);
    free_dataset(train_ds);
    free_dataset(val_ds);

    return 0;
}