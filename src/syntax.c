#include "../include/syntax.h"

#include <stdbool.h>
#include <stdio.h>

#include "../include/lexer.h"

syntax_result_t validate_token_syntax(token_t **tokens, bool allow_incomplete) {
    if (tokens == NULL || tokens[0] == NULL) {
        return SYNTAX_ERROR_MISSING_PROG;
    }

    if (tokens[0]->type == TOK_PIPE) {
        fprintf(stderr, "error: missing program\n");
        return SYNTAX_ERROR_MISSING_PROG;
    }

    size_t total_tokens = 0;
    for (size_t i = 0; tokens[i] != NULL; i++) {
        const token_t *token = tokens[i];

        if (token->type == TOK_PIPE) {
            if (tokens[i + 1] != NULL && tokens[i + 1]->type == TOK_PIPE) {
                fprintf(stderr, "error: missing program\n");
                return SYNTAX_ERROR_MISSING_PROG;
            }

            if (tokens[i + 1] != NULL &&
                (tokens[i + 1]->type == TOK_REDIRECT_OUT ||
                 tokens[i + 1]->type == TOK_REDIRECT_IN ||
                 tokens[i + 1]->type == TOK_REDIRECT_APPEND)) {
                fprintf(stderr, "error: missing program\n");
                return SYNTAX_ERROR_MISSING_PROG;
            }
        }

        if (token->type == TOK_BACKGROUND) {
            if (tokens[i + 1] != NULL) {
                fprintf(stderr, "syntax error near unexpected token `&'\n");
                return SYNTAX_ERROR_IMMEDIATE;
            }

            if (i == 0 || tokens[i - 1]->type == TOK_PIPE) {
                fprintf(stderr, "error: missing program\n");
                return SYNTAX_ERROR_MISSING_PROG;
            }
        }

        if (token->type == TOK_REDIRECT_OUT || token->type == TOK_REDIRECT_IN ||
            token->type == TOK_REDIRECT_APPEND) {
            if (tokens[i + 1] == NULL) {
                return allow_incomplete ? SYNTAX_INCOMPLETE : SYNTAX_ERROR_IMMEDIATE;
            }

            if (tokens[i + 1]->type != TOK_WORD) {
                const char *unexpected_token = ">";
                if (tokens[i + 1]->type == TOK_PIPE) {
                    unexpected_token = "|";
                } else if (tokens[i + 1]->type == TOK_REDIRECT_IN) {
                    unexpected_token = "<";
                } else if (tokens[i + 1]->type == TOK_REDIRECT_OUT) {
                    unexpected_token = ">";
                } else if (tokens[i + 1]->type == TOK_REDIRECT_APPEND) {
                    unexpected_token = ">>";
                }
                fprintf(stderr, "syntax error near unexpected token `%s'\n", unexpected_token);
                return SYNTAX_ERROR_IMMEDIATE;
            }
        }
        total_tokens++;
    }

    if (total_tokens > 0 && tokens[total_tokens - 1]->type == TOK_PIPE) {
        return allow_incomplete ? SYNTAX_INCOMPLETE : SYNTAX_ERROR_IMMEDIATE;
    }

    return SYNTAX_OK;
}
