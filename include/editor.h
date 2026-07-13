#ifndef INCLUDE_EDITOR_H_
#define INCLUDE_EDITOR_H_

#include <stddef.h>

typedef enum {
    INPUT_LINE_ERROR = -1,
    INPUT_LINE_EOF,
    INPUT_LINE_READY
} input_line_result_t;

input_line_result_t read_input_line(char *buf, size_t buffer_size, const char *prompt);

#endif // INCLUDE_EDITOR_H_
