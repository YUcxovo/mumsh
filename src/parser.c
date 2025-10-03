#include "parser.h"

#include <stdlib.h>
#include <string.h>

#include "lexer.h"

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
