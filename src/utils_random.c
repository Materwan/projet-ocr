#include "../include/utils_random.h"

double get_random(double max) {
    return ((double)rand() / RAND_MAX) * 2.0 * max - max;
}

double random_weight_ReLu(unsigned int n_in) {
    return get_random(sqrt(2.0 / (double)n_in));
}

double random_weight_sig(unsigned int n_in) {
    return get_random(1.0 / sqrt((double)n_in));
}
