#include <stdio.h>
#include <stdlib.h>

/*
 *
 *      Function main
 *
 *      Description: Main function for the solver
 * 
 *      Arguments:
 *          argc: Number of command-line arguments
 *          argv: Array of command-line arguments
 * 
 *      Return:
 *          0: ok
 *          1: word not found
 *          2: missing argument(s)
 *          3: file does not contain only capital letters
 *          4: file does not exist
 * 
 */

int main(int argc, char **argv)
{
    // Missing argument(s)
    if (argc < 3)
    {
        printf("error: missing argument(s). %s <file> <word>\n", argv[0]);
        return 2;
    }
    FILE *file = fopen(argv[1], "r");
    // File does not exist
    if (file == NULL)
    {
        printf("error: file does not exist: %s\n", argv[1]);
        return 4;
    }
    char *line = NULL;
    size_t len = 0;
    ssize_t line_len = 0;
    while ((line_len = getline(&line, &len, file)) != -1)
    {
        if (line_len > 0 && line[line_len - 1] == '\n')
        {
            line[line_len -1] = '\0';
        }
        printf("'%s'\n",line);
    }
    free(line);
    fclose(file);
    return 0;
}
