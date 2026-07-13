#include "../include/lexer.h"

#include <ctype.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "../include/arrays.h"
#include "../include/cleanup.h"

#define INITIAL_TOKEN_CAPACITY 16
#define MAX_TOKEN_LENGTH 4096

typedef enum {
    QUOTE_NONE,
    QUOTE_SINGLE,
    QUOTE_DOUBLE
} quote_state_t;

static bool is_operator_char(char c) {
    return c == '<' || c == '>' || c == '|' || c == '&';
}

static bool is_trailing_operator(const char *line) {
    size_t length = strlen(line);

    while (length > 0 && isspace((unsigned char)line[length - 1]) != 0) {
        length--;
    }

    if (length == 0) {
        return false;
    }

    char last_char = line[length - 1];
    return last_char == '>' || last_char == '<' || last_char == '|';
}

lexer_result_t *lexer_tokenize(const char *line) {
    if (line == NULL) {
        return NULL;
    }

    lexer_result_t *result = (lexer_result_t *)calloc(1, sizeof(lexer_result_t));
    if (result == NULL) {
        return NULL;
    }

    size_t capacity = INITIAL_TOKEN_CAPACITY;
    token_t **tokens = (token_t **)calloc(capacity, sizeof(token_t *));
    if (tokens == NULL) {
        free(result);
        return NULL;
    }

    size_t count = 0;
    const char *p = line;
    quote_state_t quote_state = QUOTE_NONE;

    char *word_buffer = (char *)calloc(MAX_TOKEN_LENGTH + 1, sizeof(char));
    if (word_buffer == NULL) {
        free((void *)tokens);
        free(result);
        return NULL;
    }
    size_t word_len = 0;
    bool in_word = false;

    while (*p != '\0') {
        char c = *p;

        if (quote_state == QUOTE_NONE) {
            if (c == '\'') {
                quote_state = QUOTE_SINGLE;
                in_word = true;
                p++;
                continue;
            } else if (c == '"') {
                quote_state = QUOTE_DOUBLE;
                in_word = true;
                p++;
                continue;
            }
        } else if ((quote_state == QUOTE_SINGLE && c == '\'') ||
                   (quote_state == QUOTE_DOUBLE && c == '"')) {
            quote_state = QUOTE_NONE;
            p++;
            continue;
        }

        if (quote_state != QUOTE_NONE) {
            if (word_len >= MAX_TOKEN_LENGTH) {
                fprintf(stderr, "mumsh: token too long\n");
                free(word_buffer);
                lexer_free_tokens(tokens);
                free(result);
                return NULL;
            }

            word_buffer[word_len++] = c;
            in_word = true;
            p++;
            continue;
        }

        if (isspace((unsigned char)c) != 0) {
            if (in_word) {
                word_buffer[word_len] = '\0';

                if (count >= capacity - 1) {
                    token_t **new_tokens = expand_token_array(tokens, &capacity);
                    if (new_tokens == NULL) {
                        free(word_buffer);
                        lexer_free_tokens(tokens);
                        free(result);
                        return NULL;
                    }
                    tokens = new_tokens;
                }

                tokens[count] = create_token(TOK_WORD, word_buffer);
                if (tokens[count] == NULL) {
                    free(word_buffer);
                    lexer_free_tokens(tokens);
                    free(result);
                    return NULL;
                }
                count++;

                word_len = 0;
                in_word = false;
            }
            p++;
            continue;
        }

        if (is_operator_char(c)) {
            if (in_word) {
                word_buffer[word_len] = '\0';

                if (count >= capacity - 1) {
                    token_t **new_tokens = expand_token_array(tokens, &capacity);
                    if (new_tokens == NULL) {
                        free(word_buffer);
                        lexer_free_tokens(tokens);
                        free(result);
                        return NULL;
                    }
                    tokens = new_tokens;
                }

                tokens[count] = create_token(TOK_WORD, word_buffer);
                if (tokens[count] == NULL) {
                    free(word_buffer);
                    lexer_free_tokens(tokens);
                    free(result);
                    return NULL;
                }
                count++;

                word_len = 0;
                in_word = false;
            }

            if (count >= capacity - 1) {
                token_t **new_tokens = expand_token_array(tokens, &capacity);
                if (new_tokens == NULL) {
                    free(word_buffer);
                    lexer_free_tokens(tokens);
                    free(result);
                    return NULL;
                }
                tokens = new_tokens;
            }

            if (c == '<') {
                tokens[count] = create_token(TOK_REDIRECT_IN, "<");
                p++;
            } else if (c == '>') {
                if (*(p + 1) == '>') {
                    tokens[count] = create_token(TOK_REDIRECT_APPEND, ">>");
                    p += 2;
                } else {
                    tokens[count] = create_token(TOK_REDIRECT_OUT, ">");
                    p++;
                }
            } else if (c == '|') {
                tokens[count] = create_token(TOK_PIPE, "|");
                p++;
            } else if (c == '&') {
                tokens[count] = create_token(TOK_BACKGROUND, "&");
                p++;
            }

            if (tokens[count] == NULL) {
                free(word_buffer);
                lexer_free_tokens(tokens);
                free(result);
                return NULL;
            }
            count++;
        } else {
            if (word_len >= MAX_TOKEN_LENGTH) {
                fprintf(stderr, "mumsh: token too long\n");
                free(word_buffer);
                lexer_free_tokens(tokens);
                free(result);
                return NULL;
            }

            word_buffer[word_len++] = c;
            in_word = true;
            p++;
        }
    }

    if (in_word) {
        word_buffer[word_len] = '\0';

        if (count >= capacity - 1) {
            token_t **new_tokens = expand_token_array(tokens, &capacity);
            if (new_tokens == NULL) {
                free(word_buffer);
                lexer_free_tokens(tokens);
                free(result);
                return NULL;
            }
            tokens = new_tokens;
        }

        tokens[count] = create_token(TOK_WORD, word_buffer);
        if (tokens[count] == NULL) {
            free(word_buffer);
            lexer_free_tokens(tokens);
            free(result);
            return NULL;
        }
        count++;
    }

    free(word_buffer);
    tokens[count] = NULL;

    result->tokens = tokens;
    result->incomplete_quote = (quote_state != QUOTE_NONE);
    result->needs_continuation = is_trailing_operator(line);

    return result;
}
