#include "../include/ai.h"

int main(void) {
    size_t *input_shape = malloc(sizeof(size_t) * 3);
    input_shape[0] = 3;
    input_shape[1] = 3;
    input_shape[2] = 3;
    model *m = create_model(input_shape, 3);

    add_layer(m, create_dense_layer(256, ReLu));

    init_model(m);

    summary(m);

    size_t *shape = copy_shape(input_shape, 3);
    array *input = arange_array(shape, 3);

    print_array(input);

    tensor *in = array_to_tensor(input);
    free_array(input);

    tensor *res = forward_propagation(m, in);

    print_tensor(res);

    free_tensor(in);
    free_tensor(res);

    destroy_model(m);
}