#ifndef INCLUDE_PARSER_H_
#define INCLUDE_PARSER_H_

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "./lexer.h"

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
    char *original_cmdline;
    bool background;
} Pipeline;

typedef struct parser_result {
    Pipeline *pipeline;
    bool incomplete_quote;
    bool needs_continuation;
} parser_result_t;

Command *parse_tokens(token_t **tokens);

parser_result_t *parse_pipeline(const char *line);

Pipeline *parse_pipeline_tokens(token_t **tokens);

void free_command(Command *cmd);

void free_pipeline(Pipeline *pipeline);

void free_parser_result(parser_result_t *result);

#endif // INCLUDE_PARSER_H_
