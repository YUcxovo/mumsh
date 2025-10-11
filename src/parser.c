#include "parser.h"

#include <stdlib.h>
#include <string.h>

#include "lexer.h"
#include "util.h"

#define INITIAL_ARGV_CAPACITY 16
#define INITIAL_PIPELINE_CAPACITY 4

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

static Command **expand_pipeline_array(Command **commands, size_t *capacity) {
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

Pipeline *parse_pipeline(const char *line) {
    if (line == NULL) {
        return NULL;
    }

    token_t **tokens = lexer_tokenize(line);
    if (tokens == NULL) {
        return NULL;
    }

    Pipeline *pipeline = parse_pipeline_tokens(tokens);
    lexer_free_tokens(tokens);
    return pipeline;
}

Pipeline *parse_pipeline_tokens(token_t **tokens) {
    if (tokens == NULL || tokens[0] == NULL) {
        return NULL;
    }

    Pipeline *pipeline = (Pipeline *)malloc(sizeof(Pipeline));
    if (pipeline == NULL) {
        return NULL;
    }

    pipeline->commands = NULL;
    pipeline->count = 0;
    pipeline->capacity = INITIAL_PIPELINE_CAPACITY;

    pipeline->commands = (Command **)malloc(pipeline->capacity * sizeof(Command *));
    if (pipeline->commands == NULL) {
        free(pipeline);
        return NULL;
    }

    for (size_t i = 0; i < pipeline->capacity; i++) {
        pipeline->commands[i] = NULL;
    }

    size_t token_start = 0;
    size_t token_index = 0;

    while (tokens[token_index] != NULL) {
        while (tokens[token_index] != NULL && tokens[token_index]->type != TOK_PIPE) {
            token_index++;
        }

        size_t cmd_token_num = token_index - token_start;
        if (cmd_token_num == 0) {
            free_pipeline(pipeline);
            return NULL;
        }

        token_t **cmd_tokens = (token_t **)malloc((cmd_token_num + 1) * sizeof(token_t *));
        if (cmd_tokens == NULL) {
            free_pipeline(pipeline);
            return NULL;
        }

        for (size_t i = 0; i < cmd_token_num; i++) {
            cmd_tokens[i] = tokens[token_start + i];
        }
        cmd_tokens[cmd_token_num] = NULL;

        Command *cmd = parse_tokens(cmd_tokens);
        free((void *)cmd_tokens);

        if (cmd == NULL) {
            free_pipeline(pipeline);
            return NULL;
        }

        if (pipeline->count >= pipeline->capacity) {
            Command **new_commands = expand_pipeline_array(pipeline->commands, &pipeline->capacity);
            if (new_commands == NULL) {
                free_command(cmd);
                free_pipeline(pipeline);
                return NULL;
            }
            pipeline->commands = new_commands;
        }

        pipeline->commands[pipeline->count] = cmd;
        pipeline->count++;

        if (tokens[token_index] != NULL) {
            token_index++;
            token_start = token_index;
        }
    }

    if (pipeline->count == 0) {
        free_pipeline(pipeline);
        return NULL;
    }

    // Check if the last token was a pipe (incomplete pipeline)
    size_t total_tokens = 0;
    while (tokens[total_tokens] != NULL) {
        total_tokens++;
    }

    if (total_tokens > 0 && tokens[total_tokens - 1]->type == TOK_PIPE) {
        free_pipeline(pipeline);
        return NULL;
    }

    return pipeline;
}

void free_pipeline(Pipeline *pipeline) {
    if (pipeline == NULL) {
        return;
    }

    if (pipeline->commands != NULL) {
        for (size_t i = 0; i < pipeline->count; i++) {
            free_command(pipeline->commands[i]);
        }
        free((void *)pipeline->commands);
    }

    free(pipeline);
}
