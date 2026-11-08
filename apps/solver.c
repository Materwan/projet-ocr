#include <solver/solver.h>


int main(int argc, char **argv)
{
    if (argc < 3)
    {
        printf("error: missing argument(s). %s <file> <word>\n", argv[0]);
        return 2;
    }

    return solver(argv[1], argv[2]);
}
