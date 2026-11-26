#include <common/loading.h>
#include <unistd.h>

#include "check.h"

static void test_start_loader_invalid_size(void) {
    CHECK(start_loader(0) == NULL);
}

static void test_start_loader_valid(void) {
    loader *l = start_loader(10);
    CHECK(l != NULL);

    if (l) {
        CHECK_EQ(l->nb_step, 10);
        CHECK_EQ(l->step, 0);
        CHECK_EQ(l->samples, 0);
        CHECK(l->average_step_seconds == 0.0);
        CHECK(l->start.tv_sec >= 0);
        CHECK(l->last.tv_sec >= 0);
        free(l);
    }
}

static void test_update_loader_progress(void) {
    loader *l = start_loader(10);
    CHECK(l != NULL);

    if (l) {
        nanosleep(&(struct timespec){.tv_sec = 0, .tv_nsec = 1000000}, NULL);
        update_loader(l, 1);

        CHECK_EQ(l->step, 1);
        CHECK_EQ(l->samples, 1);
        CHECK(l->average_step_seconds >= 0.0);

        nanosleep(&(struct timespec){.tv_sec = 0, .tv_nsec = 1000000}, NULL);
        update_loader(l, 5);

        CHECK_EQ(l->step, 5);
        CHECK(l->samples >= 2);
        CHECK(l->average_step_seconds >= 0.0);

        free(l);
    }
}

static void test_update_loader_rejects_invalid_steps(void) {
    loader *l = start_loader(10);
    CHECK(l != NULL);

    if (l) {
        update_loader(l, 11);
        CHECK_EQ(l->step, 0);

        nanosleep(&(struct timespec){.tv_sec = 0, .tv_nsec = 1000000}, NULL);
        update_loader(l, 1);
        CHECK_EQ(l->step, 1);

        update_loader(l, 1);
        CHECK_EQ(l->step, 1);
        CHECK_EQ(l->samples, 1);

        free(l);
    }
}

static void test_display_loader_does_not_crash(void) {
    loader *l = start_loader(10);
    CHECK(l != NULL);

    if (l) {
        display_loader(l);

        nanosleep(&(struct timespec){.tv_sec = 0, .tv_nsec = 1000000}, NULL);
        update_loader(l, 3);
        display_loader(l);

        nanosleep(&(struct timespec){.tv_sec = 0, .tv_nsec = 1000000}, NULL);
        update_loader(l, 10);
        display_loader(l);

        free(l);
    }
}

int main(void) {
    test_start_loader_invalid_size();
    test_start_loader_valid();
    test_update_loader_progress();
    test_update_loader_rejects_invalid_steps();
    test_display_loader_does_not_crash();

    printf(check_failures ? "loading tests FAILED\n"
                          : "All loading tests passed\n");
    return CHECK_SUMMARY();
}