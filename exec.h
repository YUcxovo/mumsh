#ifndef MUMSH_EXEC_H
#define MUMSH_EXEC_H

#include "parser.h"
#include <stdbool.h>

int exec_command(const Command *cmd);

#endif // MUMSH_EXEC_H
