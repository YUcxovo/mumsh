#include "parser.h"

#include <stdlib.h>
#include <string.h>

#include "lexer.h"
#include "util.h"

#define INITIAL_ARGV_CAPACITY 16

Command *parse_line(const char *line) {
    if (line == NULL) {
        return NULL;
    }

    token_t **tokens = lexer_tokenize(line);
    if (tokens == NULL) {
        return NULL;
    }

    Command *cmd = parse_tokens(tokens);
    lexer_free_tokens(tokens);
    return cmd;
}

static char **expand_argv_array(char **argv, size_t *capacity) {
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

Command *parse_tokens(token_t **tokens) {
    if (tokens == NULL || tokens[0] == NULL) {
        return NULL;
    }

    Command *cmd = (Command *)malloc(sizeof(Command));
    if (cmd == NULL) {
        return NULL;
    }

    cmd->argv = NULL;
    cmd->in.type = RD_NONE;
    cmd->in.path = NULL;
    cmd->out.type = RD_NONE;
    cmd->out.path = NULL;
    cmd->background = false;

    size_t argv_capacity = INITIAL_ARGV_CAPACITY;
    cmd->argv = (char **)malloc(argv_capacity * sizeof(char *));
    if (cmd->argv == NULL) {
        free(cmd);
        return NULL;
    }

    for (size_t i = 0; i < argv_capacity; i++) {
        cmd->argv[i] = NULL;
    }

    size_t argc = 0;
    size_t token_index = 0;

    while (tokens[token_index] != NULL) {
        const token_t *token = tokens[token_index];

        if (token->type == TOK_WORD) {
            // Word
            if (argc >= argv_capacity - 1) {
                char **new_argv = expand_argv_array(cmd->argv, &argv_capacity);
                if (new_argv == NULL) {
                    free_command(cmd);
                    return NULL;
                }
                cmd->argv = new_argv;
            }

            cmd->argv[argc] = xstrdup(token->text);
            if (cmd->argv[argc] == NULL) {
                free_command(cmd);
                return NULL;
            }
            argc++;

        } else if (token->type == TOK_REDIRECT_IN) {
            // Input
            token_index++;
            if (tokens[token_index] == NULL || tokens[token_index]->type != TOK_WORD) {
                free_command(cmd);
                return NULL;
            }

            cmd->in.type = RD_IN;
            cmd->in.path = xstrdup(tokens[token_index]->text);
            if (cmd->in.path == NULL) {
                free_command(cmd);
                return NULL;
            }

        } else if (token->type == TOK_REDIRECT_OUT) {
            // Output
            token_index++;
            if (tokens[token_index] == NULL || tokens[token_index]->type != TOK_WORD) {
                free_command(cmd);
                return NULL;
            }

            cmd->out.type = RD_OUT_TRUNC;
            cmd->out.path = xstrdup(tokens[token_index]->text);
            if (cmd->out.path == NULL) {
                free_command(cmd);
                return NULL;
            }

        } else if (token->type == TOK_REDIRECT_APPEND) {
            // Append
            token_index++;
            if (tokens[token_index] == NULL || tokens[token_index]->type != TOK_WORD) {
                free_command(cmd);
                return NULL;
            }

            cmd->out.type = RD_OUT_APPEND;
            cmd->out.path = xstrdup(tokens[token_index]->text);
            if (cmd->out.path == NULL) {
                free_command(cmd);
                return NULL;
            }
        }

        token_index++;
    }

    if (argc == 0) {
        free_command(cmd);
        return NULL;
    }

    cmd->argv[argc] = NULL;

    return cmd;
}

void free_command(Command *cmd) {
    if (cmd == NULL) {
        return;
    }

    if (cmd->argv != NULL) {
        for (size_t i = 0; cmd->argv[i] != NULL; i++) {
            free(cmd->argv[i]);
        }
        free((void *)cmd->argv);
    }

    if (cmd->in.path != NULL) {
        free(cmd->in.path);
    }
    if (cmd->out.path != NULL) {
        free(cmd->out.path);
    }

    free(cmd);
}
