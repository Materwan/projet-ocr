#include <ai/optimizer.h>

#include <ai/model.h>


int update(model *m, matrix **dW, matrix **db, double learning_rate) {
    if (!m || !dW || !db || learning_rate <= 0) return 1;
    matrix *tmp;
    matrix *neg;
    for (size_t l = 0; l < m->nb_layers; l++) {
        if (!dW[l] || !db[l]) return 1;

        tmp = m->layers[l]->weights;
        neg = matrix_mul_scal(dW[l], -1.0 * learning_rate);
        m->layers[l]->weights = matrix_add(tmp, neg);

        free_matrix(tmp);
        free_matrix(neg);

        tmp = m->layers[l]->bias;
        neg = matrix_mul_scal(db[l], -1.0 * learning_rate);
        m->layers[l]->bias = matrix_add(tmp, neg);

        free_matrix(tmp);
        free_matrix(neg);
    }

    return 0;
}