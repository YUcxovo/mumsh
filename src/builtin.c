#include "../include/builtin.h"

#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include "../include/parser.h"

#define EXIT_CODE_MAX 255
#define DECIMAL_BASE 10

bool is_builtin_command(const char *cmd_name) {
    if (cmd_name == NULL) {
        return false;
    }

    return strcmp(cmd_name, "exit") == 0 ||
           strcmp(cmd_name, "pwd") == 0;
}

int exec_builtin(const Command *cmd) {
    if (cmd == NULL || cmd->argv == NULL || cmd->argv[0] == NULL) {
        return -1;
    }

    if (strcmp(cmd->argv[0], "exit") == 0) {
        int exit_code = 0;

        if (cmd->argv[1] != NULL) {
            char *endptr = NULL;
            int64_t code = strtol(cmd->argv[1], &endptr, DECIMAL_BASE);

            if (*endptr == '\0' && code >= 0 && code <= EXIT_CODE_MAX) {
                exit_code = (int)code;
            } else {
                fprintf(stderr, "mumsh: exit: %s: numeric argument required\n", cmd->argv[1]);
                exit_code = 2;
            }
        }

        puts("exit");
        fflush(stdout);
        exit(exit_code);
    }

    if (strcmp(cmd->argv[0], "pwd") == 0) {
        char *cwd = getcwd(NULL, 0);
        if (cwd == NULL) {
            perror("mumsh: pwd");
            return 1;
        }

        printf("%s\n", cwd);
        free(cwd);
        return 0;
    }

    return -1;
}
