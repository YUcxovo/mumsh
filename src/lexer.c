#include "../include/lexer.h"

#include <ctype.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "../include/util.h"

#define INITIAL_TOKEN_CAPACITY 16
#define MAX_TOKEN_LENGTH 4096
#define MAX_TOKEN_CAPACITY (SIZE_MAX / sizeof(token_t *) / 2)

typedef enum {
    QUOTE_NONE,
    QUOTE_SINGLE,
    QUOTE_DOUBLE
} quote_state_t;

static token_t *create_token(token_type_t type, const char *text) {
    token_t *tok = (token_t *)calloc(1, sizeof(token_t));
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

void lexer_free_result(lexer_result_t *result) {
    if (result == NULL) {
        return;
    }

    if (result->tokens != NULL) {
        lexer_free_tokens(result->tokens);
    }

    free(result);
}

static bool is_operator_char(char c) {
    return c == '<' || c == '>' || c == '|' || c == '&';
}

static bool is_trailing_operator(const char *line) {
    const char *p = line + strlen(line) - 1;

    while (p >= line && isspace((unsigned char)*p) != 0) {
        p--;
    }

    return p >= line && (*p == '>' || *p == '<' || *p == '|');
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
            if (word_len < MAX_TOKEN_LENGTH) {
                word_buffer[word_len++] = c;
                in_word = true;
            }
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
            if (word_len < MAX_TOKEN_LENGTH) {
                word_buffer[word_len++] = c;
                in_word = true;
            }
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
