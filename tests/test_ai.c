#include "../include/ai.h"

#include <assert.h>
#include <math.h>

int test_layer(void) {
    layer *l_zero_units = create_dense_layer(0, NONE);
    assert(!l_zero_units);

    layer *l_normal_units = create_dense_layer(100, NONE);
    assert(l_normal_units);
    destroy_layer(l_normal_units);

    layer *l_big_units = create_dense_layer((size_t)1e100, NONE);
    assert(!l_big_units);

    return 0;
}

int test_model(void) {
    model *m_zero_size = create_model(0, 0, LOSS_BCE);
    assert(!m_zero_size);

    model *m_zero_width = create_model(0, 64, LOSS_BCE);
    assert(!m_zero_width);

    model *m_big_height = create_model(64, 100000, LOSS_BCE);
    assert(!m_big_height);

    model *m_no_layer = create_model(64, 128, LOSS_BCE);
    assert(m_no_layer);
    assert(init_model(m_no_layer));
    destroy_model(m_no_layer);

    model *m_normal = create_model(64, 128, LOSS_BCE);
    assert(m_normal);
    layer *l_normal = create_dense_layer(100, NONE);
    assert(!add_layer(m_normal, l_normal));
    assert(!init_model(m_normal));
    destroy_model(m_normal);

    return 0;
}

int test_forward(void) {
    model *m_normal = create_model(64, 128, LOSS_BCE);
    layer *l_normal_1 = create_dense_layer(256, NONE);
    layer *l_normal_2 = create_dense_layer(64, SIG);

    assert(!add_layer(m_normal, l_normal_1));
    assert(!add_layer(m_normal, l_normal_2));
    assert(!init_model(m_normal));

    matrix *input_bad_size = matrix_fill(32, 128, 1.0);
    matrix *y_pred_bad = forward_propagation(m_normal, input_bad_size);
    assert(!y_pred_bad);

    free_matrix(input_bad_size);

    matrix *input = matrix_fill(64, 128, 1.0);
    matrix *y_pred = forward_propagation(m_normal, input);

    assert(y_pred);
    assert(y_pred->width == 64);
    assert(y_pred->height == 128);

    free_matrix(input);
    free_matrix(y_pred);
    destroy_model(m_normal);

    return 0;
}

int test_backward(void) {
    model *m_normal = create_model(64, 128, LOSS_BCE);
    layer *l_normal_1 = create_dense_layer(256, NONE);
    layer *l_normal_2 = create_dense_layer(64, SIG);

    assert(!add_layer(m_normal, l_normal_1));
    assert(!add_layer(m_normal, l_normal_2));
    assert(!init_model(m_normal));

    matrix *input = matrix_fill(64, 128, 1.0);
    matrix *y_pred = forward_propagation(m_normal, input);

    matrix *y_true_bad_size = arange_matrix(64, 32);

    matrix **dW_bad;
    matrix **db_bad;

    assert(back_propagation(m_normal, y_true_bad_size, &dW_bad, &db_bad));
    assert(!dW_bad);
    assert(!db_bad);

    free_matrix(y_true_bad_size);
    
    matrix *y_true = arange_matrix(64, 128);
    
    matrix **dW;
    matrix **db;
    assert(!back_propagation(m_normal, y_true, &dW, &db));
    assert(dW);
    assert((*(dW))->width == 256);
    assert((*(dW))->height == 64);
    assert((*(dW + 1))->width == 64);
    assert((*(dW + 1))->height == 256);
    assert(db);
    assert(*(db));
    assert(*(db + 1));
    assert((*(db))->width == 256);
    assert((*(db))->height == 1);
    assert((*(db + 1))->width == 64);
    assert((*(db + 1))->height == 1);

    free_matrix(input);
    free_matrix(y_true);
    free_matrix(y_pred);

    for (size_t i = 0; i < 2; i++) {
        free_matrix(*(dW + i));
        free_matrix(*(db + i));
    }

    free(dW);
    free(db);

    destroy_model(m_normal);

    return 0;
}

int main(void) {

    test_layer();
    test_model();
    test_forward();
    test_backward();

    printf("Ai tests passed\n");
    return 0;
}