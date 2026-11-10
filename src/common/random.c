#include <common/random.h>

float get_random(float max) {
    return ((float)rand() / RAND_MAX) * 2.0 * max - max;
}

float random_weight_ReLu(unsigned int n_in) {
    return get_random(sqrt(2.0 / (float)n_in));
}

float random_weight_sig(unsigned int n_in) {
    return get_random(1.0 / sqrt((float)n_in));
}
