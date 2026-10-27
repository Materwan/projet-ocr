#include "../include/ai.h"

#include <math.h>

#define LOSS_EPS 1e-12


// BCE par échantillon, avec clamp : log(0) = -inf.
static double bce_per_sample(double a, double y) {
    double p = a;
    if (p < LOSS_EPS) p = LOSS_EPS;
    if (p > 1.0 - LOSS_EPS) p = 1.0 - LOSS_EPS;
    return -(y * log(p) + (1.0 - y) * log(1.0 - p));
}


double compute_loss(model *m, matrix *y_true) {
    if (!m || !m->layers || !y_true) return -1.0;

    layer *out = m->layers[m->nb_layers - 1];
    if (!out->last_act) return -1.0;

    size_t n = out->last_act->width * out->last_act->height;
    if (y_true->width * y_true->height != n) return -1.0;

    double sum = 0.0;
    for (size_t i = 0; i < n; i++) {
        double a = out->last_act->values[i];
        double y = y_true->values[i];

        if (m->loss == LOSS_BCE) sum += bce_per_sample(a, y);
        else {
            double d = a - y;
            sum += d * d;
        }
    }

    return sum / (double)n;
}


void loss_derivative(model *m, matrix *y_true, matrix *dZ) {
    layer *out = m->layers[m->nb_layers - 1];
    size_t n = out->last_act->width * out->last_act->height;

    for (size_t i = 0; i < n; i++) {
        double a = out->last_act->values[i];
        double y = y_true->values[i];

        if (m->loss == LOSS_BCE) {
            // sigma'(z) se simplifie algebriquement : rien a multiplier.
            dZ->values[i] = a - y;
        } else {
            dZ->values[i] = 2.0 * (a - y)
                * activation_derivative(out->act, out->last_z->values[i]);
        }
    }
}