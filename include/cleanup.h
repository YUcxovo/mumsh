#ifndef INCLUDE_CLEANUP_H_
#define INCLUDE_CLEANUP_H_

typedef struct Command Command;
typedef struct Pipeline Pipeline;
typedef struct parser_result parser_result_t;
typedef struct token token_t;
typedef struct lexer_result lexer_result_t;

void free_command(Command *cmd);
void free_pipeline(Pipeline *pipeline);
void free_parser_result(parser_result_t *result);

// Lexer cleanup functions
void lexer_free_tokens(token_t **tokens);
void lexer_free_result(lexer_result_t *result);

#endif // INCLUDE_CLEANUP_H_
