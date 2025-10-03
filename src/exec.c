#include "exec.h"

#include <stdlib.h>

#include "parser.h"

int exec_command(const Command *cmd) {
    if (cmd == NULL || cmd->argv == NULL || cmd->argv[0] == NULL) {
        return -1;
    }

    return 0;
}
