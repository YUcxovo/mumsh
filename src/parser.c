#include "../include/parser.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "../include/arrays.h"
#include "../include/cleanup.h"
#include "../include/lexer.h"
#include "../include/syntax.h"
#include "../include/util.h"

#define INITIAL_ARGV_CAPACITY 16
#define INITIAL_PIPELINE_CAPACITY 4

Command *parse_tokens(token_t **tokens) {
    if (tokens == NULL || tokens[0] == NULL) {
        return NULL;
    }

    Command *cmd = (Command *)calloc(1, sizeof(Command));
    if (cmd == NULL) {
        return NULL;
    }

    size_t argv_capacity = INITIAL_ARGV_CAPACITY;
    cmd->argv = (char **)calloc(argv_capacity, sizeof(char *));
    if (cmd->argv == NULL) {
        free(cmd);
        return NULL;
    }

    size_t argc = 0;
    size_t token_index = 0;

    bool starts_with_redirect = false;
    if (tokens[0]->type == TOK_REDIRECT_IN || tokens[0]->type == TOK_REDIRECT_OUT ||
        tokens[0]->type == TOK_REDIRECT_APPEND) {
        starts_with_redirect = true;
    }

    while (tokens[token_index] != NULL) {
        const token_t *token = tokens[token_index];

        if (token->type == TOK_WORD) {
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

        } else if (token->type == TOK_BACKGROUND) {
            cmd->background = true;
        } else {
            token_index++;
            if (tokens[token_index] == NULL) {
                free_command(cmd);
                return NULL;
            }

            if (token->type == TOK_REDIRECT_IN) {
                if (cmd->in.type != RD_NONE) {
                    fprintf(stderr, "error: duplicated input redirection\n");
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
                if (cmd->out.type != RD_NONE) {
                    fprintf(stderr, "error: duplicated output redirection\n");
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
                if (cmd->out.type != RD_NONE) {
                    fprintf(stderr, "error: duplicated output redirection\n");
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
        }

        token_index++;
    }

    if (argc == 0) {
        if (starts_with_redirect || cmd->in.type != RD_NONE || cmd->out.type != RD_NONE) {
            fprintf(stderr, "error: missing program\n");
            free_command(cmd);
            return NULL;
        }
        free_command(cmd);
        return NULL;
    }

    cmd->argv[argc] = NULL;
    return cmd;
}

Pipeline *parse_pipeline_tokens(token_t **tokens) {
    syntax_result_t syntax_result = validate_token_syntax(tokens, false);
    if (syntax_result != SYNTAX_OK) {
        return NULL;
    }

    Pipeline *pipeline = (Pipeline *)calloc(1, sizeof(Pipeline));
    if (pipeline == NULL) {
        return NULL;
    }

    pipeline->capacity = INITIAL_PIPELINE_CAPACITY;

    pipeline->commands = (Command **)calloc(pipeline->capacity, sizeof(Command *));
    if (pipeline->commands == NULL) {
        free(pipeline);
        return NULL;
    }

    size_t token_start = 0;
    size_t token_index = 0;

    if (tokens == NULL) {
        free(pipeline);
        return NULL;
    }

    while (tokens[token_index] != NULL) {
        while (tokens[token_index] != NULL && tokens[token_index]->type != TOK_PIPE) {
            token_index++;
        }

        size_t cmd_token_num = token_index - token_start;
        if (cmd_token_num == 0) {
            fprintf(stderr, "error: missing program\n");
            free_pipeline(pipeline);
            return NULL;
        }

        token_t **cmd_tokens = (token_t **)calloc(cmd_token_num + 1, sizeof(token_t *));
        if (cmd_tokens == NULL) {
            free_pipeline(pipeline);
            return NULL;
        }
        for (size_t i = 0; i < cmd_token_num; i++) {
            cmd_tokens[i] = tokens[token_start + i];
        }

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

    if (pipeline->count > 1) {
        for (size_t i = 0; i < pipeline->count; i++) {
            if (i != 0 && pipeline->commands[i]->in.type != RD_NONE) {
                fprintf(stderr, "error: duplicated input redirection\n");
                free_pipeline(pipeline);
                return NULL;
            }

            if (i != pipeline->count - 1 && pipeline->commands[i]->out.type != RD_NONE) {
                fprintf(stderr, "error: duplicated output redirection\n");
                free_pipeline(pipeline);
                return NULL;
            }
        }
    }

    if (pipeline->count > 0 && pipeline->commands[pipeline->count - 1]->background) {
        pipeline->background = true;
    }

    return pipeline;
}

parser_result_t *parse_pipeline(const char *line) {
    if (line == NULL) {
        return NULL;
    }

    parser_result_t *result = (parser_result_t *)calloc(1, sizeof(parser_result_t));
    if (result == NULL) {
        return NULL;
    }

    lexer_result_t *lexer_result = lexer_tokenize(line);
    if (lexer_result == NULL) {
        free(result);
        return NULL;
    }

    result->incomplete_quote = lexer_result->incomplete_quote;
    result->needs_continuation = lexer_result->needs_continuation;

    if (lexer_result->tokens != NULL && !result->incomplete_quote) {
        syntax_result_t syntax_check = validate_token_syntax(lexer_result->tokens, true);
        if (syntax_check == SYNTAX_ERROR_IMMEDIATE || syntax_check == SYNTAX_ERROR_MISSING_PROG) {
            result->pipeline = NULL;
            result->needs_continuation = false;
            result->incomplete_quote = false;
            lexer_free_result(lexer_result);
            return result;
        }
    }

    if (result->incomplete_quote || result->needs_continuation) {
        result->pipeline = NULL;
        lexer_free_result(lexer_result);
        return result;
    }

    result->pipeline = parse_pipeline_tokens(lexer_result->tokens);

    if (result->pipeline != NULL) {
        result->pipeline->original_cmdline = xstrdup(line);
        if (result->pipeline->original_cmdline == NULL) {
            free_pipeline(result->pipeline);
            result->pipeline = NULL;
        }
    }

    lexer_free_result(lexer_result);
    return result;
}
