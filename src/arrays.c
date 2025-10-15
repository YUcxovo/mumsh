#include "../include/arrays.h"

#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>

#define MAX_TOKEN_CAPACITY (SIZE_MAX / sizeof(token_t *) / 2)

#include "../include/lexer.h"
#include "../include/parser.h"
#include "../include/util.h"

char **expand_argv_array(char **argv, size_t *capacity) {
    size_t old_capacity = *capacity;
    size_t new_capacity = old_capacity * 2;

    if (new_capacity < old_capacity) {
        return NULL;
    }
    char **new_argv = (char **)realloc((void *)argv, new_capacity * sizeof(char *));
    if (new_argv == NULL) {
        return NULL;
    }
    for (size_t i = old_capacity; i < new_capacity; i++) {
        new_argv[i] = NULL;
    }

    *capacity = new_capacity;
    return new_argv;
}

Command **expand_pipeline_array(Command **commands, size_t *capacity) {
    size_t old_capacity = *capacity;
    size_t new_capacity = old_capacity * 2;

    if (new_capacity < old_capacity) {
        return NULL;
    }

    Command **new_commands = (Command **)realloc((void *)commands, new_capacity * sizeof(Command *));
    if (new_commands == NULL) {
        return NULL;
    }
    for (size_t i = old_capacity; i < new_capacity; i++) {
        new_commands[i] = NULL;
    }
    *capacity = new_capacity;
    return new_commands;
}

token_t *create_token(token_type_t type, const char *text) {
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

token_t **expand_token_array(token_t **tokens, size_t *capacity) {
    size_t old_capacity = *capacity;

    if (old_capacity > MAX_TOKEN_CAPACITY) {
        return NULL;
    }

    size_t new_capacity = old_capacity * 2;

    if (new_capacity < old_capacity || new_capacity > MAX_TOKEN_CAPACITY) {
        return NULL;
    }

    token_t **new_tokens = (token_t **)realloc((void *)tokens, new_capacity * sizeof(token_t *));
    if (new_tokens == NULL) {
        return NULL;
    }

    for (size_t i = old_capacity; i < new_capacity; i++) {
        new_tokens[i] = NULL;
    }

    *capacity = new_capacity;
    return new_tokens;
}
