#include <solver/solver.h>

#include <unistd.h>

#include "check.h"

#define GRID_PATH "test_solver_grid.txt"

static const char *grid_rows[] = {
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

static void write_file(const char *path, const char *content)
{
    FILE *file = fopen(path, "w");
    if (file == NULL)
        return;
    fputs(content, file);
    fclose(file);
}

static void write_grid(const char *path, const char *eol)
{
    FILE *file = fopen(path, "w");
    if (file == NULL)
        return;
    fputs("\n", file);
    for (size_t i = 0; i < sizeof(grid_rows) / sizeof(grid_rows[0]); i++)
        fprintf(file, "%s%s", grid_rows[i], eol);
    fputs("\n", file);
    fclose(file);
}

// Runs solver and stores what it printed on stdout in out
static int run_solver(char *path, char *word, char *out, size_t size)
{
    fflush(stdout);
    int saved = dup(STDOUT_FILENO);
    FILE *capture = tmpfile();
    dup2(fileno(capture), STDOUT_FILENO);

    int ret = solver(path, word);

    fflush(stdout);
    dup2(saved, STDOUT_FILENO);
    close(saved);

    rewind(capture);
    size_t n = fread(out, 1, size - 1, capture);
    out[n] = '\0';
    fclose(capture);
    return ret;
}

static void expect_solver(char *path, char *word, int expected_ret,
                          const char *expected_out)
{
    char out[256];
    int ret = run_solver(path, word, out, sizeof(out));
    if (ret != expected_ret || strcmp(out, expected_out) != 0)
    {
        fprintf(stderr,
                "  FAIL %s:%s: got %d \"%s\" (expected %d \"%s\")\n",
                path, word, ret, out, expected_ret, expected_out);
        check_failures++;
    }
}

int main(void)
{
    printf("Running solver tests...\n");

    expect_solver("test_solver_missing_file.txt", "word", 4,
                  "error: file does not exist: test_solver_missing_file.txt\n");

    write_file(GRID_PATH, "");
    expect_solver(GRID_PATH, "word", 3, "error: file is empty\n");

    write_file(GRID_PATH, "\n\r\n\n");
    expect_solver(GRID_PATH, "word", 3, "error: file is empty\n");

    write_grid(GRID_PATH, "\n");
    expect_solver(GRID_PATH, "epita", 1, "Not found\n");
    expect_solver(GRID_PATH, "AAA", 1, "Not found\n");
    expect_solver(GRID_PATH, "HORIZONTAL", 0, "(0,0)(9,0)\n");
    expect_solver(GRID_PATH, "HoRiZoNtAl", 0, "(0,0)(9,0)\n");
    expect_solver(GRID_PATH, "VERTical", 0, "(9,7)(9,0)\n");
    expect_solver(GRID_PATH, "diagonal", 0, "(0,1)(7,8)\n");
    expect_solver(GRID_PATH, "GOLDORAK", 0, "(8,1)(1,8)\n");

    write_grid(GRID_PATH, "\r\n");
    expect_solver(GRID_PATH, "diagonal", 0, "(0,1)(7,8)\n");

    expect_solver(GRID_PATH, "", 5, "error: invalid_arguments\n");

    write_file(GRID_PATH, "ABC\nABCD\n");
    expect_solver(GRID_PATH, "ABC", 5, "error: uneven_rows\n");

    remove(GRID_PATH);

    printf(check_failures ? "solver tests FAILED\n"
                          : "All solver tests passed\n");
    return CHECK_SUMMARY();
}
