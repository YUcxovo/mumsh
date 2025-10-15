#ifndef INCLUDE_ARRAYS_H_
#define INCLUDE_ARRAYS_H_

#include <stddef.h>
#include <stdint.h>

typedef struct Command Command;
typedef struct token token_t;
typedef uint8_t token_type_t;

char **expand_argv_array(char **argv, size_t *capacity);
Command **expand_pipeline_array(Command **commands, size_t *capacity);

token_t *create_token(token_type_t type, const char *text);
token_t **expand_token_array(token_t **tokens, size_t *capacity);

#endif // INCLUDE_ARRAYS_H_
