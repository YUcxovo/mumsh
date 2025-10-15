#ifndef INCLUDE_CLEANUP_H_
#define INCLUDE_CLEANUP_H_

typedef struct Command Command;
typedef struct Pipeline Pipeline;
typedef struct parser_result parser_result_t;

void free_command(Command *cmd);
void free_pipeline(Pipeline *pipeline);
void free_parser_result(parser_result_t *result);

#endif // INCLUDE_CLEANUP_H_
