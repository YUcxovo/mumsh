#include "../include/lexer.h"

#include <ctype.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "../include/util.h"

#define INITIAL_TOKEN_CAPACITY 16
#define MAX_TOKEN_LENGTH 4096
#define MAX_TOKEN_CAPACITY (SIZE_MAX / sizeof(token_t *) / 2)

static token_t *create_token(token_type_t type, const char *text) {
    token_t *tok = (token_t *)malloc(sizeof(token_t));
    if (tok == NULL) {
        return NULL;
    }

    tok->type = type;
    tok->text = xstrdup(text);
    if (tok->text == NULL && text != NULL) {
        free(tok);
        return NULL;
    }

    return tok;
}

static token_t **expand_token_array(token_t **tokens, size_t *capacity) {
    size_t old_capacity = *capacity;

    if (old_capacity > MAX_TOKEN_CAPACITY) {
        return NULL;
    }

    size_t new_capacity = old_capacity * 2;

    if (new_capacity < old_capacity || new_capacity > MAX_TOKEN_CAPACITY) {
        return NULL;
    }

    void *temp = (void *)tokens;
    token_t **new_tokens = (token_t **)realloc(temp, new_capacity * sizeof(token_t *));
    if (new_tokens == NULL) {
        return NULL;
    }

    for (size_t i = old_capacity; i < new_capacity; i++) {
        new_tokens[i] = NULL;
    }

    *capacity = new_capacity;
    return new_tokens;
}

token_t **lexer_tokenize(const char *line) {
    if (line == NULL) {
        return NULL;
    }

    size_t capacity = INITIAL_TOKEN_CAPACITY;
    token_t **tokens = (token_t **)malloc(capacity * sizeof(token_t *));
    if (tokens == NULL) {
        return NULL;
    }

    for (size_t i = 0; i < capacity; i++) {
        tokens[i] = NULL;
    }

    size_t count = 0;
    const char *p = line;

    while (*p != '\0') {
        while (isspace((unsigned char)*p) != 0) {
            p++;
        }
        if (*p == '\0') {
            break;
        }

        if (count >= capacity - 1) {
            token_t **new_tokens = expand_token_array(tokens, &capacity);
            if (new_tokens == NULL) {
                lexer_free_tokens(tokens);
                return NULL;
            }
            tokens = new_tokens;
        }

        if (*p == '<') {
            // Input
            tokens[count] = create_token(TOK_REDIRECT_IN, "<");
            if (tokens[count] == NULL) {
                lexer_free_tokens(tokens);
                return NULL;
            }
            count++;
            p++;
        } else if (*p == '>') {
            if (*(p + 1) == '>') {
                // Append
                tokens[count] = create_token(TOK_REDIRECT_APPEND, ">>");
                if (tokens[count] == NULL) {
                    lexer_free_tokens(tokens);
                    return NULL;
                }
                count++;
                p += 2;
            } else {
                // Output
                tokens[count] = create_token(TOK_REDIRECT_OUT, ">");
                if (tokens[count] == NULL) {
                    lexer_free_tokens(tokens);
                    return NULL;
                }
                count++;
                p++;
            }
        } else if (*p == '|') {
            // Pipe
            tokens[count] = create_token(TOK_PIPE, "|");
            if (tokens[count] == NULL) {
                lexer_free_tokens(tokens);
                return NULL;
            }
            count++;
            p++;
        } else {
            // Word
            const char *start = p;
            while (*p != '\0' && isspace((unsigned char)*p) == 0 &&
                   *p != '<' && *p != '>' && *p != '|') {
                p++;
            }

            size_t len = (size_t)(p - start);

            if (len > MAX_TOKEN_LENGTH) {
                lexer_free_tokens(tokens);
                return NULL;
            }

            char *word = (char *)malloc(len + 1);
            if (word == NULL) {
                lexer_free_tokens(tokens);
                return NULL;
            }

            (void)strncpy(word, start, len);
            word[len] = '\0';

            tokens[count] = create_token(TOK_WORD, word);
            free(word);

            if (tokens[count] == NULL) {
                lexer_free_tokens(tokens);
                return NULL;
            }

            count++;
        }
    }

    tokens[count] = NULL;
    return tokens;
}

static void lexer_free_tokens_helper(token_t **tokens, size_t count) {
    if (tokens == NULL) {
        return;
    }

    for (size_t i = 0; i < count; i++) {
        if (tokens[i] != NULL) {
            if (tokens[i]->text != NULL) {
                free(tokens[i]->text);
                tokens[i]->text = NULL;
            }
            free(tokens[i]);
            tokens[i] = NULL;
        }
    }

    free((void *)tokens);
}

void lexer_free_tokens(token_t **tokens) {
    if (tokens == NULL) {
        return;
    }

    size_t count = 0;
    while (tokens[count] != NULL) {
        count++;
    }

    lexer_free_tokens_helper(tokens, count);
}
