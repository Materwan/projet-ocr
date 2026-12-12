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
                    float value = *get_matrix_elt(d->X, pixel, sample);
                    if (value != 0.0 && value != 1.0)
                        pixels_are_binary = 0;
                }

                size_t label_count = 0;
                size_t sample_label = 0;
                for (size_t label = 0; label < 26; label++) {
                    float value = *get_matrix_elt(d->y, label, sample);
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

            // framed like at run time: the longest side of a letter fills
            // the 28 pixels, so its ink touches two opposite borders
            int letters_are_framed = 1;
            for (size_t sample = 0; sample < d->nb_sample; sample++) {
                int top = 0, bottom = 0, left = 0, right = 0;
                for (size_t i = 0; i < 28; i++) {
                    top |= *get_matrix_elt(d->X, i, sample) == 1.0;
                    bottom |= *get_matrix_elt(d->X, 27 * 28 + i, sample) == 1.0;
                    left |= *get_matrix_elt(d->X, i * 28, sample) == 1.0;
                    right |= *get_matrix_elt(d->X, i * 28 + 27, sample) == 1.0;
                }
                if (!(top && bottom) && !(left && right))
                    letters_are_framed = 0;
            }
            CHECK(letters_are_framed);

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

// Sample s has X = {s, 2 * s} and y = one-hot of (s % 26): a row moved
// without its label, or only partly, can be detected.
static dataset *make_dataset(size_t n) {
    dataset *d = malloc(sizeof(dataset));
    d->nb_sample = n;
    d->X = create_matrix(2, n);
    d->y = create_matrix(26, n);

    for (size_t s = 0; s < n; s++) {
        *get_matrix_elt(d->X, 0, s) = (float)s;
        *get_matrix_elt(d->X, 1, s) = (float)(2 * s);
        for (size_t c = 0; c < 26; c++)
            *get_matrix_elt(d->y, c, s) = (float)(c == s % 26);
    }

    return d;
}

// Mark the id of every row in `seen` (n ids). Fails on an id out of range,
// on a duplicate, or on a row whose X / y no longer match its id.
static int rows_are_valid(const dataset *d, size_t n, unsigned char *seen) {
    for (size_t r = 0; r < d->nb_sample; r++) {
        size_t id = (size_t)*get_matrix_elt(d->X, 0, r);
        if (id >= n || seen[id]) return 0;
        seen[id] = 1;

        if (*get_matrix_elt(d->X, 1, r) != (float)(2 * id)) return 0;
        for (size_t c = 0; c < 26; c++)
            if (*get_matrix_elt(d->y, c, r) != (float)(c == id % 26))
                return 0;
    }

    return 1;
}

static void test_shuffle_dataset(void) {
    dataset *d = make_dataset(100);
    unsigned char seen[100] = {0};

    srand(1);
    shuffle_dataset(d);

    // every sample is still there exactly once, with its own label
    CHECK_EQ(d->nb_sample, 100);
    CHECK(rows_are_valid(d, 100, seen));

    size_t moved = 0;
    for (size_t r = 0; r < 100; r++)
        if (*get_matrix_elt(d->X, 0, r) != (float)r)
            moved++;
    CHECK(moved > 50);

    free_dataset(d);
}

static void test_shuffle_dataset_seed(void) {
    dataset *a = make_dataset(100);
    dataset *b = make_dataset(100);

    srand(42);
    shuffle_dataset(a);
    srand(42);
    shuffle_dataset(b);

    int same = 1;
    for (size_t r = 0; r < 100; r++)
        if (*get_matrix_elt(a->X, 0, r) != *get_matrix_elt(b->X, 0, r))
            same = 0;
    CHECK(same);

    free_dataset(a);
    free_dataset(b);
}

static void test_shuffle_dataset_single(void) {
    dataset *d = make_dataset(1);
    unsigned char seen[1] = {0};

    shuffle_dataset(d);

    CHECK(rows_are_valid(d, 1, seen));

    free_dataset(d);
}

static void test_split_dataset(void) {
    dataset *d = make_dataset(100);
    dataset *train = NULL;
    dataset *val = NULL;

    CHECK_EQ(split_dataset(d, 0.75f, &train, &val), 0);
    free_dataset(d);    // the split must be a copy, not a view of d
    CHECK(train != NULL);
    CHECK(val != NULL);

    if (train && val) {
        CHECK_EQ(train->nb_sample, 75);
        CHECK_EQ(train->X->width, 2);
        CHECK_EQ(train->X->height, 75);
        CHECK_EQ(train->y->width, 26);
        CHECK_EQ(train->y->height, 75);
        CHECK_EQ(val->nb_sample, 25);
        CHECK_EQ(val->X->width, 2);
        CHECK_EQ(val->X->height, 25);
        CHECK_EQ(val->y->width, 26);
        CHECK_EQ(val->y->height, 25);

        // no shuffle: train is rows 0..74 and val rows 75..99, in order
        unsigned char seen[100] = {0};
        CHECK(rows_are_valid(train, 100, seen));
        CHECK(rows_are_valid(val, 100, seen));
        CHECK_EQ(*get_matrix_elt(train->X, 0, 0), 0);
        CHECK_EQ(*get_matrix_elt(train->X, 0, 74), 74);
        CHECK_EQ(*get_matrix_elt(val->X, 0, 0), 75);
        CHECK_EQ(*get_matrix_elt(val->X, 0, 24), 99);
    }

    free_dataset(train);
    free_dataset(val);
}

static void test_split_dataset_shuffled(void) {
    dataset *d = make_dataset(100);
    dataset *train = NULL;
    dataset *val = NULL;

    srand(3);
    shuffle_dataset(d);
    CHECK_EQ(split_dataset(d, 0.75f, &train, &val), 0);
    free_dataset(d);

    if (train && val) {
        // no sample lost, none in both sets
        unsigned char seen[100] = {0};
        CHECK_EQ(train->nb_sample + val->nb_sample, 100);
        CHECK(rows_are_valid(train, 100, seen));
        CHECK(rows_are_valid(val, 100, seen));
    }

    free_dataset(train);
    free_dataset(val);
}

static void test_split_dataset_invalid_ratio(void) {
    dataset *d = make_dataset(100);
    dataset *train = NULL;
    dataset *val = NULL;

    CHECK_EQ(split_dataset(d, 0.0f, &train, &val), 1);    // empty train
    CHECK_EQ(split_dataset(d, 0.001f, &train, &val), 1);  // rounds to 0
    CHECK_EQ(split_dataset(d, 1.0f, &train, &val), 1);    // empty val
    CHECK_EQ(split_dataset(d, 1.5f, &train, &val), 1);
    CHECK(train == NULL);
    CHECK(val == NULL);

    free_dataset(d);
}

int main(void) {
    test_load_dataset_invalid_path();
    test_load_dataset();
    test_free_dataset_null();
    test_shuffle_dataset();
    test_shuffle_dataset_seed();
    test_shuffle_dataset_single();
    test_split_dataset();
    test_split_dataset_shuffled();
    test_split_dataset_invalid_ratio();

    printf(check_failures ? "dataset tests FAILED\n"
                          : "All dataset tests passed\n");
    return CHECK_SUMMARY();
}
