#ifndef MUMSH_PARSER_H
#define MUMSH_PARSER_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "lexer.h"

typedef uint8_t redirect_type_t;
// Redirection type value macros
#define RD_NONE ((redirect_type_t)0)
#define RD_IN ((redirect_type_t)1)         // <
#define RD_OUT_TRUNC ((redirect_type_t)2)  // >
#define RD_OUT_APPEND ((redirect_type_t)3) // >>

typedef struct Redirect {
    redirect_type_t type;
    char *path;
} Redirect;

typedef struct Command {
    char **argv;
    Redirect in;
    Redirect out;
    bool background;
} Command;

typedef struct Pipeline {
    Command **commands;
    size_t count;
    size_t capacity;
} Pipeline;

Command *parse_line(const char *line);

Command *parse_tokens(token_t **tokens);

Pipeline *parse_pipeline(const char *line);

Pipeline *parse_pipeline_tokens(token_t **tokens);

void free_command(Command *cmd);

void free_pipeline(Pipeline *pipeline);

#endif // MUMSH_PARSER_H
