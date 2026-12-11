#include <math.h>

#include <ai/loss.h>
#include <ai/model.h>

static float bce_per_sample(float a, float y) {
    double p = a;
    double target = y;
    if (p < LOSS_EPS) p = LOSS_EPS;
    if (p > 1.0 - LOSS_EPS) p = 1.0 - LOSS_EPS;
    return (float)-(target * log(p) + (1.0 - target) * log(1.0 - p));
}


static float cce_per_class(float a, float y) {
    double p = a;
    if (p < LOSS_EPS) p = LOSS_EPS;
    return (float)-(y * log(p));
}


float compute_loss(model *m, matrix *y_true) {
    if (!m || !m->layers || !y_true) return -1.0;

    layer *out = m->layers[m->nb_layers - 1];
    if (!out->last_act) return -1.0;

    size_t n = out->last_act->width * out->last_act->height;
    if (y_true->width * y_true->height != n) return -1.0;

    float sum = 0.0;
    for (size_t i = 0; i < n; i++) {
        float a = out->last_act->values[i];
        float y = y_true->values[i];

        if (m->loss == LOSS_BCE) sum += bce_per_sample(a, y);
        else if (m->loss == LOSS_CCE) sum += cce_per_class(a, y);
        else {
            float d = a - y;
            sum += d * d;
        }
    }

    // CCE is a sum over the classes of a sample, averaged over the samples.
    if (m->loss == LOSS_CCE) return sum / (float)out->last_act->height;
    return sum / (float)n;
}


void loss_derivative(model *m, matrix *y_true, matrix *dZ) {
    layer *out = m->layers[m->nb_layers - 1];
    size_t n = out->last_act->width * out->last_act->height;

    for (size_t i = 0; i < n; i++) {
        float a = out->last_act->values[i];
        float y = y_true->values[i];

        if (m->loss == LOSS_BCE || m->loss == LOSS_CCE) {
            // La derivee de l'activation (sigmoide pour BCE, softmax pour
            // CCE) se simplifie algebriquement : rien a multiplier.
            dZ->values[i] = a - y;
        } else {
            dZ->values[i] = 2.0 * (a - y)
                * activation_derivative(out->act, out->last_z->values[i]);
        }
    }
}