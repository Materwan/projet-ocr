#include <ai/ai.h>

#include "check.h"

int main(void) {
    printf("Running ai tests...\n");

    // Builds, trains and frees a model end to end.
    CHECK_EQ(ai_example(), 0);

    printf(check_failures ? "ai tests FAILED\n" : "All ai tests passed\n");
    return CHECK_SUMMARY();
}
