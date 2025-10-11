#include "../include/builtin.h"

#include <limits.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include "../include/parser.h"

#define EXIT_CODE_MAX 255
#define DECIMAL_BASE 10
#define MAX_PATH_LEN 4096

bool is_builtin_command(const char *cmd_name) {
    if (cmd_name == NULL) {
        return false;
    }

    return strcmp(cmd_name, "exit") == 0 ||
           strcmp(cmd_name, "pwd") == 0 ||
           strcmp(cmd_name, "cd") == 0;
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

    if (strcmp(cmd->argv[0], "cd") == 0) {
        static char prev_cwd[MAX_PATH_LEN] = {0};
        const char *path = cmd->argv[1];
        char current_cwd[MAX_PATH_LEN];

        // Check for too many arguments
        if (cmd->argv[1] != NULL && cmd->argv[2] != NULL) {
            fprintf(stderr, "mumsh: cd: too many arguments\n");
            return 1;
        }

        // Get current working directory before changing
        if (getcwd(current_cwd, sizeof(current_cwd)) == NULL) {
            perror("mumsh: cd");
            return 1;
        }

        // Handle different cd arguments
        if (path == NULL || path[0] == '\0' || strcmp(path, "~") == 0) {
            // cd or cd ~ - go to home directory
            path = getenv("HOME");
            if (path == NULL) {
                fprintf(stderr, "mumsh: cd: HOME not set\n");
                return 1;
            }
        } else if (strcmp(path, "-") == 0) {
            // cd - - go to previous directory
            if (prev_cwd[0] == '\0') {
                fprintf(stderr, "mumsh: cd: OLDPWD not set\n");
                return 1;
            }
            path = prev_cwd;
        }

        // Change directory
        if (chdir(path) == -1) {
            perror("mumsh: cd");
            return 1;
        }

        // Save current directory as previous for next cd -
        strncpy(prev_cwd, current_cwd, sizeof(prev_cwd) - 1);
        prev_cwd[sizeof(prev_cwd) - 1] = '\0';

        // Print new directory for cd -
        if (cmd->argv[1] != NULL && strcmp(cmd->argv[1], "-") == 0) {
            char *new_cwd = getcwd(NULL, 0);
            if (new_cwd != NULL) {
                printf("%s\n", new_cwd);
                free(new_cwd);
            }
        }

        return 0;
    }

    return -1;
}
