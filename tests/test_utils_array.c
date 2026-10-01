#include "../include/utils_array.h"

int main(void) {

    size_t *shape = malloc(sizeof(size_t) * 3);
    shape[0] = 3;
    shape[1] = 3;
    shape[2] = 3;

    array *a1 = arange_array(shape, 3);
    array *a2 = identity_array(3, 3);

    print_array(a1);
    print_array(a2);

    free_array(a1);
    free_array(a2);
}