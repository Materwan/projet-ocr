#ifndef PIPELINE_H
#define PIPELINE_H

#include <image/image.h>
#include <processing/get_letter.h>

#include <stddef.h>

typedef enum {
    OK = 0,                 // 0 = success, as everywhere in the project
    ERR_NO_IMAGE_DETECT,    // load, deskew or binarization failed
    ERR_NO_GRID_DETECT,     // workflow() found no grid
    ERR_NO_LETTER_DETECT,   // letter_recognition() failed
    ERR_SAVE                // save_image() failed
} PipelineError;

// What the image contains: the letters of the grid and the words to search
typedef struct {
    char **grid;        // grid[row] is a null-terminated string of rows chars
    size_t rows;
    size_t cols;
    char **words;       // words[i] is a null-terminated string
    size_t nb_words;
    Rect *cells;        // cells[row * cols + col]: position of each letter
                        // of the grid in annotated
    Image *annotated;   // copy of the image with a red square per letter
} Detection;


/*
 *
 *      Function pipeline_init
 *
 *      Description: load the letter recognition model. Call it once
 *                   before detect.
 *
 *      Arguments:
 *          model_path: path to the model file
 *
 *      Return:
 *          0: if the model is loaded
 *          1: otherwise
 *
 */
int pipeline_init(const char *model_path);

/*
 *
 *      Function pipeline_free
 *
 *      Description: free the model loaded by pipeline_init
 *
 */
void pipeline_free(void);

/*
 *
 *      Function detect
 *
 *      Description: read the grid and the words of the image at path.
 *                   A tilted image is straightened first. The file is
 *                   not modified: the annotated (and straightened) copy
 *                   is in out->annotated.
 *
 *      Arguments:
 *          path: path of the image file
 *          out: the detection to fill (free it with free_detection)
 *
 *      Return:
 *          OK: if success
 *          ERR_NO_IMAGE_DETECT: the image cannot be loaded, straightened
 *                               or binarized
 *          ERR_NO_GRID_DETECT: no grid found
 *          ERR_NO_LETTER_DETECT: the letters cannot be recognized
 *
 */
PipelineError detect(const char *path, Detection *out);

/*
 *
 *      Function detect_image
 *
 *      Description: same as detect, on an image already loaded (and maybe
 *                   corrected). The image is not modified.
 *
 */
PipelineError detect_image(const Image *image, Detection *out);

/*
 *
 *      Function free_detection
 *
 *      Description: free everything detect allocated
 *
 *      Arguments:
 *          d: the detection to free
 *
 */
void free_detection(Detection *d);

/*
 *      Function pipeline_error_message
 *
 *      Description: short message for an error
 *
 *      Return:
 *          const char*: a static string, never NULL
 */
const char *pipeline_error_message(PipelineError err);

#endif
