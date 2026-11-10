#include <common/loading.h>

static double seconds_between(const struct timespec *start,
                              const struct timespec *end) {
    return (double)(end->tv_sec - start->tv_sec)
        + (double)(end->tv_nsec - start->tv_nsec) / 1000000000.0;
}


loader *start_loader(size_t nb_step) {
    if (nb_step == 0) return NULL;

    loader *l = malloc(sizeof(loader));
    if (!l) return NULL;

    if (clock_gettime(CLOCK_MONOTONIC, &l->start) != 0) {
        perror("clock_gettime");
        free(l);
        return NULL;
    }
    l->last = l->start;

    l->nb_step = nb_step;
    l->step = 0;
    l->samples = 0;
    l->average_step_seconds = 0.0;

    return l;
}


void update_loader(loader *l, size_t step) {
    struct timespec now;

    if (!l || step > l->nb_step || step < l->step) {
        return;
    }

    if (step == l->step) {
        return;
    }

    if (clock_gettime(CLOCK_MONOTONIC, &now) != 0) {
        perror("clock_gettime");
        return;
    }

    double sample = seconds_between(&l->last, &now)
        / (double)(step - l->step);
    if (l->samples == 0) {
        l->average_step_seconds = sample;
    }
    else {
        l->average_step_seconds = 0.9 * l->average_step_seconds
            + 0.1 * sample;
    }
    l->samples++;
    l->last = now;
    l->step = step;
}


void display_loader(loader *l) {
    struct timespec now;
    if (clock_gettime(CLOCK_MONOTONIC, &now) != 0) {
        perror("clock_gettime");
        return;
    }

    double elapsed = seconds_between(&l->start, &now);
    if (l->step == 0) {
        printf("\r0/%zu : [          ] | --/--", l->nb_step);
    }
    else if (l->step != l->nb_step) {
        char bar[11];
        double progress = (double)l->step / (double)l->nb_step;
        size_t completed = progress >= 1.0
            ? 10 : (size_t)(progress * 10.0);

        size_t equals = completed == 10 ? 10
            : completed == 0 ? 0 : completed - 1;
        for (size_t i = 0; i < equals; i++) bar[i] = '=';
        if (completed < 10) bar[equals++] = '>';
        while (equals < 10) bar[equals++] = ' ';
        bar[10] = '\0';

        if (l->samples >= 3 && elapsed >= 0.5) {
            double total = elapsed + l->average_step_seconds
                * (double)(l->nb_step - l->step);
            printf("\r%zu/%zu : [%s] | %.2f/%.2f", l->step, l->nb_step,
                   bar, elapsed, total);
        }
        else {
            printf("\r%zu/%zu : [%s] | %.2f/--", l->step, l->nb_step,
                   bar, elapsed);
        }
        fflush(stdout);
    }
    else {
        printf("\r%zu/%zu : [==========] | %.2f\033[K", l->step, l->nb_step,
               elapsed);
        fflush(stdout);
        printf("\n");
    }
}