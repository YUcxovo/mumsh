#include "../include/cleanup.h"

#include <stdlib.h>

#include "../include/parser.h"

void free_command(Command *cmd) {
    if (cmd == NULL) {
        return;
    }

    if (cmd->argv != NULL) {
        for (size_t i = 0; cmd->argv[i] != NULL; i++) {
            free(cmd->argv[i]);
        }
        free(cmd->argv);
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
        free(pipeline->commands);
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
