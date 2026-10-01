#include "../include/ai.h"

int main(void) {
    size_t *input_shape = malloc(sizeof(size_t) * 3);
    input_shape[0] = 10;
    input_shape[1] = 50;
    input_shape[2] = 3;
    model *m = create_model(input_shape, 3);

    add_layer(m, create_conv2d_layer(64, 3, 2, 0, NONE));
    add_layer(m, create_maxpool_layer(3, 2));
    add_layer(m, create_dense_layer(256, ReLu));

    init_model(m);

    summary(m);

    destroy_model(m);
}