// tests/test_letter_groups.c: reading order and groups of letters
#include <processing/letter_groups.h>
#include "check.h"
#include "letter_fixtures.h"

// ----------------------------------------------------------------------------
// sort_reading_order (reading order: lines by ascending y, then ascending x)
// ----------------------------------------------------------------------------
int test_sort_reading_order_lines(void) {
    // Letters already grouped by line, scrambled inside each line:
    // expected reading order (lines top to bottom, left to right).
    static const size_t pos[6][2] = {
        {20, 0}, {0, 0}, {10, 0}, {10, 10}, {0, 10}, {20, 10},
    };
    static const size_t expected[6][2] = {
        {0, 0}, {10, 0}, {20, 0}, {0, 10}, {10, 10}, {20, 10},
    };
    Letter *letters = make_letters(pos, 6);
    CHECK(letters);

    sort_reading_order(letters, 6, 2);
    check_order(letters, expected, 6);

    free_letters(letters, 6);
    return 0;
}

int test_sort_reading_order_scrambled(void) {
    // Same letters, but the lines are mixed (this is what filter_by_height
    // gives, since it sorts by height).
    static const size_t pos[6][2] = {
        {20, 10}, {0, 0}, {10, 10}, {20, 0}, {0, 10}, {10, 0},
    };
    static const size_t expected[6][2] = {
        {0, 0}, {10, 0}, {20, 0}, {0, 10}, {10, 10}, {20, 10},
    };
    Letter *letters = make_letters(pos, 6);
    CHECK(letters);

    sort_reading_order(letters, 6, 2);
    check_order(letters, expected, 6);

    free_letters(letters, 6);
    return 0;
}

int test_sort_reading_order_margin(void) {
    // The y differ by less than the margin: same line, so only x counts
    static const size_t pos[3][2] = {
        {10, 2}, {0, 0}, {20, 1},
    };
    static const size_t expected[3][2] = {
        {0, 0}, {10, 2}, {20, 1},
    };
    Letter *letters = make_letters(pos, 3);
    CHECK(letters);

    sort_reading_order(letters, 3, 3);
    check_order(letters, expected, 3);

    free_letters(letters, 3);
    return 0;
}

int test_sort_reading_order_edge(void) {
    sort_reading_order(NULL, 0, 5);

    Letter *one = malloc(sizeof(Letter));
    one[0] = make_letter_at(7, 8, 1, 1);
    sort_reading_order(one, 1, 5);
    CHECK_EQ(one[0].rectangle->x, 7);
    CHECK_EQ(one[0].rectangle->y, 8);
    free_letters(one, 1);
    return 0;
}

// ----------------------------------------------------------------------------
// append_letter
// ----------------------------------------------------------------------------
int test_append_letter(void) {
    Letter a = make_letter_at(0, 0, 1, 1);
    Letter b = make_letter_at(5, 0, 1, 1);
    Letter c = make_letter_at(9, 0, 1, 1);

    List_letters *list = append_letter(NULL, a);
    CHECK(list);
    if (!list)
        return 1;
    CHECK(list->letter.rectangle == a.rectangle);
    CHECK(!list->next);
    CHECK(list->last == list);

    // adding keeps the same head and moves the tail
    CHECK(append_letter(list, b) == list);
    CHECK(append_letter(list, c) == list);
    CHECK_EQ(count_list(list), 3);
    CHECK(list->next->letter.rectangle == b.rectangle);
    CHECK(list->last->letter.rectangle == c.rectangle);
    CHECK(!list->last->next);

    while (list)
    {
        List_letters *next = list->next;
        free(list);
        list = next;
    }
    free(a.rectangle);
    free(b.rectangle);
    free(c.rectangle);
    return 0;
}

// ----------------------------------------------------------------------------
// group_letters
// ----------------------------------------------------------------------------
int test_groups(void) {
    CHECK(!group_letters(NULL, 3, 3, 150));

    Letter *letters = make_fixture();
    CHECK(letters);
    if (!letters)
        return 1;
    CHECK(!group_letters(letters, 0, 3, 150));

    // 4 x 6 letters, percent 150: max gap 16, so the grid letters (pitch
    // 10 / 12) join, the stray one stays alone.
    Letter_Groups *groups = group_letters(letters, FIXTURE_SIZE, 3, 150);
    CHECK(groups);
    if (!groups)
    {
        free_letters(letters, FIXTURE_SIZE);
        return 1;
    }

    // no letter is lost
    CHECK_EQ(count_all(groups), FIXTURE_SIZE);

    CHECK_EQ(count_list(groups->group), 1);
    CHECK_EQ(groups->group->letter.rectangle->x, 0);
    CHECK(groups->next);
    if (groups->next)
    {
        CHECK_EQ(count_list(groups->next->group), 6);
        CHECK_EQ(groups->next->group->letter.rectangle->x, 100);
        CHECK(!groups->next->next);
    }

    free_groups(groups, letters, FIXTURE_SIZE);
    return 0;
}

int test_groups_single_letter(void) {
    static const size_t pos[1][2] = { {5, 5} };
    Letter *letters = make_letters(pos, 1);
    CHECK(letters);
    if (!letters)
        return 1;

    Letter_Groups *groups = group_letters(letters, 1, 3, 150);
    CHECK(groups);
    if (groups)
    {
        CHECK_EQ(count_list(groups->group), 1);
        CHECK(!groups->next);
        free_groups(groups, letters, 1);
    }
    else
        free_letters(letters, 1);
    return 0;
}

// ----------------------------------------------------------------------------
// find_largest_group
// ----------------------------------------------------------------------------
int test_group_max_size(void) {
    size_t nb = 42;
    CHECK_EQ(find_largest_group(NULL, &nb), 0);
    CHECK_EQ(nb, 0);

    // groups of 1, 3 and 2 letters: the biggest is the second one
    static const size_t pos[6][2] = {
        {0, 0}, {10, 0}, {20, 0}, {30, 0}, {40, 0}, {50, 0},
    };
    static const size_t sizes[3] = { 1, 3, 2 };
    Letter *letters = make_letters(pos, 6);
    CHECK(letters);
    if (!letters)
        return 1;
    Letter_Groups *groups = build_groups(letters, sizes, 3);
    CHECK(groups);
    if (!groups)
    {
        free_letters(letters, 6);
        return 1;
    }

    CHECK_EQ(find_largest_group(groups, &nb), 1);
    CHECK_EQ(nb, 3);

    free_groups(groups, letters, 6);
    return 0;
}

int test_group_max_size_tie(void) {
    // two groups of the same size: the first one wins
    static const size_t pos[4][2] = {
        {0, 0}, {10, 0}, {20, 0}, {30, 0},
    };
    static const size_t sizes[2] = { 2, 2 };
    Letter *letters = make_letters(pos, 4);
    CHECK(letters);
    if (!letters)
        return 1;
    Letter_Groups *groups = build_groups(letters, sizes, 2);
    CHECK(groups);
    if (!groups)
    {
        free_letters(letters, 4);
        return 1;
    }

    size_t nb = 0;
    CHECK_EQ(find_largest_group(groups, &nb), 0);
    CHECK_EQ(nb, 2);

    free_groups(groups, letters, 4);
    return 0;
}

int test_free_groups_null(void) {
    free_groups(NULL, NULL, 0);
    return 0;
}

int main(void) {
    test_sort_reading_order_lines();
    test_sort_reading_order_scrambled();
    test_sort_reading_order_margin();
    test_sort_reading_order_edge();
    test_append_letter();
    test_groups();
    test_groups_single_letter();
    test_group_max_size();
    test_group_max_size_tie();
    test_free_groups_null();
    printf(check_failures ? "letter_groups tests FAILED\n"
                          : "letter_groups tests passed\n");
    return CHECK_SUMMARY();
}
