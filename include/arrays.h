#ifndef INCLUDE_ARRAYS_H_
#define INCLUDE_ARRAYS_H_

#include <stddef.h>

typedef struct Command Command;

char **expand_argv_array(char **argv, size_t *capacity);
Command **expand_pipeline_array(Command **commands, size_t *capacity);

#endif // INCLUDE_ARRAYS_H_
