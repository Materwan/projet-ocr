#include "../include/array.h"


array *create_array(size_t *shape, size_t dimension) {
    array *res = malloc(sizeof(array));
    if (!res) return NULL;

    size_t size = 1;
    for (size_t i = 0; i < dimension; i++) size *= shape[i];

    res->values = malloc(sizeof(double) * size);
    if (!res->values) { free(res); return NULL; }

    res->size = size;
    res->dimension = dimension;
    res->shape = shape;

    return res;
}


void free_array(array *a) {
    if (a == NULL)
        return;
    if (a->values != NULL)
        free(a->values);
    if (a->shape != NULL)
        free(a->shape);
    free(a);
}


double *get_array_elt(array *a, size_t *pos) {
    size_t size = a->size;
    double *arr = a->values;
    for (size_t i = 0;i<a->dimension;i++)
        if (pos[i]>= a->shape[i]) return 0;
    for (size_t d = 0; d < a->dimension; d++) {
        size /= a->shape[d];
        arr = arr + (pos[d] * size);
    }
    return arr;
}


static void print_array_rec(array *a, size_t *pos, size_t depth) {
    size_t dim = a->shape[depth];
    int is_last_dim = (depth == a->dimension - 1);
    int truncate = dim > MAX_DIMENSION_PRINT;

    printf("[");
    for (size_t i = 0; i < dim; i++) {
        if (truncate && i == MAX_DIMENSION_PRINT / 2) {
            printf(is_last_dim ? " ... , " : " ...,\n");
            if (!is_last_dim) {
                for (size_t k = 0; k <= depth; k++) printf(" ");
            }
            i = dim - (MAX_DIMENSION_PRINT / 2);
            continue;
        }

        pos[depth] = i;

        if (is_last_dim) {
            double v = *get_array_elt(a, pos);
            printf("%*.2f", PRINT_DIGIT, v);
        } else {
            print_array_rec(a, pos, depth + 1);
        }

        if (i + 1 < dim) {
            printf(is_last_dim ? ", " : ",\n");
            if (!is_last_dim) {
                for (size_t k = 0; k <= depth; k++) printf(" ");
            }
        }
    }
    printf("]");
}


void print_array(array *a) {
    if (!a) { printf("NULL\n"); return; };

    printf("Shape : (");
    for (size_t i = 0; i < a->dimension; i++) {
        printf("%lu%s", (unsigned long)a->shape[i],
            (i + 1 < a->dimension) ? ", " : "");
    }
    printf(")\n");

    size_t *pos = malloc(sizeof(size_t) * a->dimension);
    if (!pos) return;

    print_array_rec(a, pos, 0);
    printf("\n");

    free(pos);
}


static void array_mul_scal_rec(
    array *a, array *res, size_t *pos, size_t depth, double scalar
) {
    size_t dim = a->shape[depth];
    int is_last_dim = (depth == a->dimension - 1);

    for (size_t i = 0; i < dim; i++) {
        pos[depth] = i;

        if (is_last_dim) {
            *get_array_elt(res, pos) = *get_array_elt(a, pos) * scalar;
        } else {
            array_mul_scal_rec(a, res, pos, depth + 1, scalar);
        }
    }
}


array *array_mul_scal(array *a, double scalar) {
    if (!a) return NULL;

    array *res = create_array(a->shape, a->dimension);
    if (!res) return NULL;

    size_t *pos = calloc(a->dimension, sizeof(size_t));
    array_mul_scal_rec(a, res, pos, 0, scalar);
    free(pos);

    return res;
}


static void array_fill_rec(
    array *res, size_t *pos, size_t depth, double value
) {
    size_t dim = res->shape[depth];
    int is_last_dim = (depth == res->dimension - 1);

    for (size_t i = 0; i < dim; i++) {
        pos[depth] = i;

        if (is_last_dim) {
            *get_array_elt(res, pos) = value;
        } else {
            array_fill_rec(res, pos, depth + 1, value);
        }
    }
}


array *array_fill(size_t *shape, size_t dimension, double value) {
    array *res = create_array(shape, dimension);

    size_t *pos = calloc(res->dimension, sizeof(size_t));
    array_fill_rec(res, pos, 0, value);
    free(pos);

    return res;
}


static void identity_rec(array *res, size_t *pos, size_t depth) {
    size_t dim = res->shape[depth];
    int is_last_dim = (depth == res->dimension - 1);

    for (size_t i = 0; i < dim; i++) {
        pos[depth] = i;

        if (is_last_dim) {
            int all_equal = 1;
            for (size_t d = 1; d < res->dimension; d++) {
                if (pos[d] != pos[0]) {
                    all_equal = 0;
                    break;
                }
            }
            *get_array_elt(res, pos) = all_equal ? 1.0 : 0.0;
        } else {
            identity_rec(res, pos, depth + 1);
        }
    }
}


array *identity_array(size_t size, size_t dimension) {
    size_t *shape = malloc(sizeof(size_t) * dimension);
    for (size_t i = 0; i < dimension; i++)
        shape[i] = size;
    array *res = create_array(shape, dimension);

    size_t *pos = calloc(res->dimension, sizeof(size_t));
    identity_rec(res, pos, 0);
    free(pos);

    return res;
}


array *arange_array(size_t *shape, size_t dimension) {
    array *res = create_array(shape, dimension);

    double value = 1.0;
    for (size_t pos = 0; pos < res->size; pos++) {
        res->values[pos] = value;
        value += 1.0;
    }

    return res;
}


size_t *copy_shape(size_t *shape, size_t dim) {
    if (!shape) return NULL;
    size_t *res = malloc(sizeof(size_t) * dim);
    for (size_t i = 0; i < dim; i++)
        res[i] = shape[i];

    return res;
}


void array_map(array *a, array_mapping_function func) {
    for (size_t i = 0; i < a->size; i++) {
        a->values[i] = func(a->values[i]);
    }
}
