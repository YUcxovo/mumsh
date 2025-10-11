#ifndef INCLUDE_BUILTIN_H_
#define INCLUDE_BUILTIN_H_

#include "./parser.h"

// Check if a command is a built-in command
bool is_builtin_command(const char *cmd_name);

// Execute a built-in command
int exec_builtin(const Command *cmd);

#endif // INCLUDE_BUILTIN_H_
