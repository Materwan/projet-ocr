#include <interface/interface.h>

#include "check.h"

int main(void) {

    CHECK(1);

    printf(check_failures ? "interface tests FAILED\n"
                          : "All interface tests passed\n");

    return CHECK_SUMMARY();
}