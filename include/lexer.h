#ifndef INCLUDE_LEXER_H_
#define INCLUDE_LEXER_H_

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

typedef uint8_t token_type_t;
// Token value macros
#define TOK_WORD ((token_type_t)1)
#define TOK_REDIRECT_IN ((token_type_t)2)     // <
#define TOK_REDIRECT_OUT ((token_type_t)3)    // >
#define TOK_REDIRECT_APPEND ((token_type_t)4) // >>
#define TOK_PIPE ((token_type_t)5)            // |
#define TOK_BACKGROUND ((token_type_t)6)      // &

typedef struct token {
    token_type_t type;
    char *text;
} token_t;

typedef struct lexer_result {
    token_t **tokens;
    bool incomplete_quote;
    bool needs_continuation;
} lexer_result_t;

lexer_result_t *lexer_tokenize(const char *line);

void lexer_free_tokens(token_t **tokens);
void lexer_free_result(lexer_result_t *result);

#endif // INCLUDE_LEXER_H_
