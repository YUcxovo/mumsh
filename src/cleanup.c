#include "../include/cleanup.h"

#include <stdlib.h>

#include "../include/lexer.h"
#include "../include/parser.h"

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

    if (pipeline->original_cmdline != NULL) {
        free(pipeline->original_cmdline);
    }

    free(pipeline);
}

void free_parser_result(parser_result_t *result) {
    if (result == NULL) {
        return;
    }

    if (result->pipeline != NULL) {
        free_pipeline(result->pipeline);
    }

    free(result);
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
