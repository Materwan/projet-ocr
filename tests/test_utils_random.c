#include "../include/utils_random.h"

int main(void) {

    srand(42); // Diffine the seed of random

    printf("%f\n", get_random(5.0));
    printf("%f\n", random_weight_ReLu(32));
    printf("%f\n", random_weight_sig(128));

    return 0;
}