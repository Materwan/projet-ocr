#include <assert.h>
#include <stdio.h>
#include "../include/search_word.h"

int main(void)
{
    printf("Running search_word tests...\n");

    Search_result r1 = search_word(NULL, 3, "word");
    assert(r1.status == STATUS_ERROR);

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
    assert(r2.status == STATUS_NOT_FOUND);

    Search_result r3 = search_word(grid, 0, "word");
    assert(r3.status == STATUS_ERROR);

    Search_result r4 = search_word(grid, 1, NULL);
    assert(r4.status == STATUS_ERROR);

    Search_result r5 = search_word(grid, 9, "HoRiZoNtAl");
    assert(r5.status == STATUS_FOUND);
    assert(r5.coordinates.x_0 == 0);
    assert(r5.coordinates.y_0 == 0);
    assert(r5.coordinates.x_1 == 9);
    assert(r5.coordinates.y_1 == 0);

    Search_result r6 = search_word(grid, 9, "VERTical");
    assert(r6.status == STATUS_FOUND);
    assert(r6.coordinates.x_0 == 9);
    assert(r6.coordinates.y_0 == 7);
    assert(r6.coordinates.x_1 == 9);
    assert(r6.coordinates.y_1 == 0);

    Search_result r7 = search_word(grid, 9, "diagonal");
    assert(r7.status == STATUS_FOUND);
    assert(r7.coordinates.x_0 == 0);
    assert(r7.coordinates.y_0 == 1);
    assert(r7.coordinates.x_1 == 7);
    assert(r7.coordinates.y_1 == 8);

    Search_result r8 = search_word(grid, 9, "find");
    assert(r8.status == STATUS_FOUND);
    assert(r8.coordinates.x_0 == 4);
    assert(r8.coordinates.y_0 == 8);
    assert(r8.coordinates.x_1 == 1);
    assert(r8.coordinates.y_1 == 5);

    Search_result r9 = search_word(grid, 9, "hello");
    assert(r9.status == STATUS_FOUND);
    assert(r9.coordinates.x_0 == 9);
    assert(r9.coordinates.y_0 == 8);
    assert(r9.coordinates.x_1 == 5);
    assert(r9.coordinates.y_1 == 8);

    Search_result r10 = search_word(grid, 9, "world");
    assert(r10.status == STATUS_FOUND);
    assert(r10.coordinates.x_0 == 5);
    assert(r10.coordinates.y_0 == 5);
    assert(r10.coordinates.x_1 == 1);
    assert(r10.coordinates.y_1 == 5);

    Search_result r11 = search_word(grid, 9, "GOLDORAK");
    assert(r11.status == STATUS_FOUND);
    assert(r11.coordinates.x_0 == 8);
    assert(r11.coordinates.y_0 == 1);
    assert(r11.coordinates.x_1 == 1);
    assert(r11.coordinates.y_1 == 8);

    Search_result r12 = search_word(grid, 9, "epita");
    assert(r12.status == STATUS_NOT_FOUND);

    printf("All search_word tests passed\n");
    return 0;
}
