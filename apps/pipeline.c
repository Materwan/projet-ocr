#include <pipeline/pipeline.h>
#include <solver/search_word.h>

#include <stdio.h>

// Usage: pipeline <input image>
// Prints the grid, then the coordinates of each word found in it
int main(int argc, char *argv[]) {
    if (argc != 2) {
        fprintf(stderr, "Usage: %s <input image>\n", argv[0]);
        return 1;
    }
    if (pipeline_init("./model")) {
        fprintf(stderr, "Model not loaded\n");
        return 1;
    }

    Detection d;
    if (detect(argv[1], &d)) {
        fprintf(stderr, "No grid found in %s\n", argv[1]);
        pipeline_free();
        return 1;
    }

    for (size_t row = 0; row < d.rows; row++)
        printf("%s\n", d.grid[row]);

    for (size_t i = 0; i < d.nb_words; i++) {
        Search_result r = search_word(d.grid, d.rows, d.words[i]);
        if (r.status == STATUS_FOUND)
            printf("%s (%d,%d)(%d,%d)\n", d.words[i],
                r.coordinates.x_0, r.coordinates.y_0,
                r.coordinates.x_1, r.coordinates.y_1);
        else
            printf("%s Not found\n", d.words[i]);
    }

    free_detection(&d);
    pipeline_free();
    return 0;
}
