#include "exec.h"

#include <fcntl.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/wait.h>
#include <unistd.h>

#include "parser.h"

#define EXIT_CODE_MAX 255
#define EXIT_CODE_COMMAND_NOT_FOUND 127
#define EXIT_CODE_SIGNAL_BASE 128
#define DECIMAL_BASE 10

static bool is_builtin_command(const char *cmd_name) {
    if (cmd_name == NULL) {
        return false;
    }

    return strcmp(cmd_name, "exit") == 0;
}

static int exec_builtin(const Command *cmd) {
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

        exit(exit_code);
    }

    return -1;
}

static int exec_external(const Command *cmd) {
    if (cmd == NULL || cmd->argv == NULL || cmd->argv[0] == NULL) {
        return -1;
    }

    pid_t pid = fork();

    if (pid == -1) {
        perror("mumsh: fork");
        return -1;
    } else if (pid == 0) {
        // TODO: Redirections

        if (execvp(cmd->argv[0], cmd->argv) == -1) {
            perror(cmd->argv[0]);
            exit(EXIT_CODE_COMMAND_NOT_FOUND);
        }

        exit(1);

    } else {
        int status = 0;

        if (!cmd->background) {
            if (waitpid(pid, &status, 0) == -1) {
                perror("mumsh: waitpid");
                return -1;
            }

            if (WIFEXITED(status)) {
                return WEXITSTATUS(status);
            } else if (WIFSIGNALED(status)) {
                return EXIT_CODE_SIGNAL_BASE + WTERMSIG(status);
            }
        } else {
            printf("[%d]\n", pid);
            return 0;
        }
    }

    return -1;
}

int exec_command(const Command *cmd) {
    if (cmd == NULL || cmd->argv == NULL || cmd->argv[0] == NULL) {
        return -1;
    }

    if (is_builtin_command(cmd->argv[0])) {
        return exec_builtin(cmd);
    }

    return exec_external(cmd);
}
