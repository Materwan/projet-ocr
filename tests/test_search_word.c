#include <solver/search_word.h>

#include "check.h"

int main(void)
{
    printf("Running search_word tests...\n");

    Search_result r1 = search_word(NULL, 3, "word");
    CHECK(r1.status == STATUS_ERROR);

    char *grid[] = {
        "HORIZONTAL",
        "DXRAHCLBGA",
        "DIKCILEOKC",
        "IGAJHYLYHI",
        "HGFGODTIOT",
        "GDLROWKBFR",
        "PLNRDNERGE",
        "JHAIDUAJGV",
        "UKGFFOLLEH"
    };

    Search_result r2 = search_word(grid, 3, "AAA");
    CHECK(r2.status == STATUS_NOT_FOUND);

    Search_result r3 = search_word(grid, 0, "word");
    CHECK(r3.status == STATUS_ERROR);

    Search_result r4 = search_word(grid, 1, NULL);
    CHECK(r4.status == STATUS_ERROR);

    Search_result r5 = search_word(grid, 9, "HoRiZoNtAl");
    CHECK(r5.status == STATUS_FOUND);
    CHECK(r5.coordinates.x_0 == 0);
    CHECK(r5.coordinates.y_0 == 0);
    CHECK(r5.coordinates.x_1 == 9);
    CHECK(r5.coordinates.y_1 == 0);

    Search_result r6 = search_word(grid, 9, "VERTical");
    CHECK(r6.status == STATUS_FOUND);
    CHECK(r6.coordinates.x_0 == 9);
    CHECK(r6.coordinates.y_0 == 7);
    CHECK(r6.coordinates.x_1 == 9);
    CHECK(r6.coordinates.y_1 == 0);

    Search_result r7 = search_word(grid, 9, "diagonal");
    CHECK(r7.status == STATUS_FOUND);
    CHECK(r7.coordinates.x_0 == 0);
    CHECK(r7.coordinates.y_0 == 1);
    CHECK(r7.coordinates.x_1 == 7);
    CHECK(r7.coordinates.y_1 == 8);

    Search_result r8 = search_word(grid, 9, "find");
    CHECK(r8.status == STATUS_FOUND);
    CHECK(r8.coordinates.x_0 == 4);
    CHECK(r8.coordinates.y_0 == 8);
    CHECK(r8.coordinates.x_1 == 1);
    CHECK(r8.coordinates.y_1 == 5);

    Search_result r9 = search_word(grid, 9, "hello");
    CHECK(r9.status == STATUS_FOUND);
    CHECK(r9.coordinates.x_0 == 9);
    CHECK(r9.coordinates.y_0 == 8);
    CHECK(r9.coordinates.x_1 == 5);
    CHECK(r9.coordinates.y_1 == 8);

    Search_result r10 = search_word(grid, 9, "world");
    CHECK(r10.status == STATUS_FOUND);
    CHECK(r10.coordinates.x_0 == 5);
    CHECK(r10.coordinates.y_0 == 5);
    CHECK(r10.coordinates.x_1 == 1);
    CHECK(r10.coordinates.y_1 == 5);

    Search_result r11 = search_word(grid, 9, "GOLDORAK");
    CHECK(r11.status == STATUS_FOUND);
    CHECK(r11.coordinates.x_0 == 8);
    CHECK(r11.coordinates.y_0 == 1);
    CHECK(r11.coordinates.x_1 == 1);
    CHECK(r11.coordinates.y_1 == 8);

    Search_result r12 = search_word(grid, 9, "epita");
    CHECK(r12.status == STATUS_NOT_FOUND);

    printf(check_failures ? "search_word tests FAILED\n"
                          : "All search_word tests passed\n");
    return CHECK_SUMMARY();
}
