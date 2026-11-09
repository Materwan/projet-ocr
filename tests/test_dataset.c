#include <ai/dataset.h>

#include "check.h"

static void test_load_dataset(void) {
    dataset *d = load_dataset("./tests/data");
    CHECK(d != NULL);
    if (!d) return;

    CHECK(d->nb_sample > 0);
    CHECK(d->X != NULL);
    CHECK(d->y != NULL);

    if (d->X && d->y) {
        CHECK_EQ(d->X->width, 28 * 28);
        CHECK_EQ(d->X->height, d->nb_sample);
        CHECK_EQ(d->y->width, 26);
        CHECK_EQ(d->y->height, d->nb_sample);

        if (d->X->width == 28 * 28 &&
            d->X->height == d->nb_sample &&
            d->y->width == 26 &&
            d->y->height == d->nb_sample) {
            int pixels_are_binary = 1;
            int labels_are_one_hot = 1;
            size_t samples_per_label[26] = {0};

            for (size_t sample = 0; sample < d->nb_sample; sample++) {
                for (size_t pixel = 0; pixel < 28 * 28; pixel++) {
                    double value = *get_matrix_elt(d->X, pixel, sample);
                    if (value != 0.0 && value != 1.0)
                        pixels_are_binary = 0;
                }

                size_t label_count = 0;
                size_t sample_label = 0;
                for (size_t label = 0; label < 26; label++) {
                    double value = *get_matrix_elt(d->y, label, sample);
                    if (value == 1.0) {
                        label_count++;
                        sample_label = label;
                    } else if (value != 0.0) {
                        labels_are_one_hot = 0;
                    }
                }
                if (label_count != 1) {
                    labels_are_one_hot = 0;
                } else {
                    samples_per_label[sample_label]++;
                }
            }

            CHECK(pixels_are_binary);
            CHECK(labels_are_one_hot);
            int every_label_has_samples = 1;
            for (size_t label = 0; label < 26; label++)
                if (samples_per_label[label] == 0)
                    every_label_has_samples = 0;
            CHECK(every_label_has_samples);
        }
    }

    free_dataset(d);
}

static void test_load_dataset_invalid_path(void) {
    CHECK(load_dataset("./missing_dataset_for_test") == NULL);
}

static void test_free_dataset_null(void) {
    free_dataset(NULL);
}

int main(void) {
    test_load_dataset_invalid_path();
    test_load_dataset();
    test_free_dataset_null();

    return CHECK_SUMMARY();
}
