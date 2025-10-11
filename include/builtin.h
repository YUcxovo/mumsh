#ifndef INCLUDE_BUILTIN_H_
#define INCLUDE_BUILTIN_H_

#include "./parser.h"

bool is_builtin_command(const char *cmd_name);

int exec_builtin(const Command *cmd);

#endif // INCLUDE_BUILTIN_H_
