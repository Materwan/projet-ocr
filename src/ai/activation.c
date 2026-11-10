#include <ai/activation.h>

#include <ai/layer.h>


float ReLu(float x) {
    if (x > 0) return x;
    else return 0;
}


float sigmoid(float x) {
    return 1.0 / (1.0 + exp(-x));
}


static float ReLu_derivate(float x) {
    if (x > 0) return 1;
    else return 0;
}


static float sigmoid_derivate(float x) {
    return sigmoid(x) * (1.0 - sigmoid(x));
}


void apply_activation_derivative(layer *l, matrix *dZ) {
    if (l->act == NONE || !l->last_z) return;

    for (size_t y = 0; y < dZ->height; y++) {
        for (size_t x = 0; x < dZ->width; x++) {
            float z = *get_matrix_elt(l->last_z, x, y);
            float d = ((l->act == RELU) ?
                ReLu_derivate(z) : sigmoid_derivate(z));
            *get_matrix_elt(dZ, x, y) *= d;
        }
    }
}


float activation_derivative(activation_function act, float z) {
    if (act == RELU) return ReLu_derivate(z);
    if (act == SIG) return sigmoid_derivate(z);
    return 1.0;
}