#ifndef INCLUDE_SYNTAX_H_
#define INCLUDE_SYNTAX_H_

#include <stdbool.h>

typedef struct token token_t;

typedef enum {
    SYNTAX_OK,
    SYNTAX_ERROR_IMMEDIATE,
    SYNTAX_ERROR_MISSING_PROG,
    SYNTAX_INCOMPLETE
} syntax_result_t;

syntax_result_t validate_token_syntax(token_t **tokens, bool allow_incomplete);

#endif // INCLUDE_SYNTAX_H_
