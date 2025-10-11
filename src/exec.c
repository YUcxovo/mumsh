#include "../include/exec.h"

#include <fcntl.h>
#include <signal.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/wait.h>
#include <unistd.h>

#include "../include/parser.h"

#define EXIT_CODE_MAX 255
#define EXIT_CODE_COMMAND_NOT_FOUND 127
#define EXIT_CODE_SIGNAL_BASE 128
#define DECIMAL_BASE 10
#define FILE_PERMISSIONS 0644

static int setup_input_redirection(const Redirect *redirect);
static int setup_output_redirection(const Redirect *redirect);
static void setup_pipeline_io(size_t cmd_index, size_t total_commands, int (*pipes)[2]);
static void cleanup_pipes(int (*pipes)[2], size_t pipe_count);
static void cleanup_processes(pid_t *pids, size_t process_count);
static int execute_child_process(const Command *cmd, size_t cmd_index,
                                 size_t total_commands, int (*pipes)[2]);
static int exec_external(const Command *cmd);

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

        puts("exit");
        fflush(stdout);
        exit(exit_code);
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

// Helper function to set up input redirection
static int setup_input_redirection(const Redirect *redirect) {
    if (redirect == NULL || redirect->type != RD_IN) {
        return 0; // No redirection needed
    }

    int in_fd = open(redirect->path, O_RDONLY);
    if (in_fd == -1) {
        perror(redirect->path);
        return -1;
    }

    if (dup2(in_fd, STDIN_FILENO) == -1) {
        perror("mumsh: dup2 stdin");
        close(in_fd);
        return -1;
    }

    close(in_fd);
    return 0;
}

// Helper function to set up output redirection
static int setup_output_redirection(const Redirect *redirect) {
    if (redirect == NULL || redirect->type == RD_NONE) {
        return 0; // No redirection needed
    }

    int flags = O_WRONLY | O_CREAT;
    if (redirect->type == RD_OUT_TRUNC) {
        flags |= O_TRUNC;
    } else if (redirect->type == RD_OUT_APPEND) {
        flags |= O_APPEND;
    } else {
        return 0; // Not an output redirection
    }

    int out_fd = open(redirect->path, flags, FILE_PERMISSIONS);
    if (out_fd == -1) {
        perror(redirect->path);
        return -1;
    }

    if (dup2(out_fd, STDOUT_FILENO) == -1) {
        perror("mumsh: dup2 stdout");
        close(out_fd);
        return -1;
    }

    close(out_fd);
    return 0;
}

// Helper function to set up pipeline input/output for a command
static void setup_pipeline_io(size_t cmd_index, size_t total_commands, int (*pipes)[2]) {
    // Set up input
    if (cmd_index > 0) {
        // Not first command - read from previous pipe
        if (dup2(pipes[cmd_index - 1][0], STDIN_FILENO) == -1) {
            perror("mumsh: dup2 stdin");
            exit(EXIT_CODE_COMMAND_NOT_FOUND);
        }
    }

    // Set up output
    if (cmd_index < total_commands - 1) {
        // Not last command - write to next pipe
        if (dup2(pipes[cmd_index][1], STDOUT_FILENO) == -1) {
            perror("mumsh: dup2 stdout");
            exit(EXIT_CODE_COMMAND_NOT_FOUND);
        }
    }
}

// Helper function to close all pipes
static void cleanup_pipes(int (*pipes)[2], size_t pipe_count) {
    if (pipes == NULL) {
        return;
    }

    for (size_t i = 0; i < pipe_count; i++) {
        close(pipes[i][0]);
        close(pipes[i][1]);
    }
}

// Helper function to kill all processes in case of error
static void cleanup_processes(pid_t *pids, size_t process_count) {
    if (pids == NULL) {
        return;
    }

    for (size_t i = 0; i < process_count; i++) {
        if (pids[i] > 0) {
            kill(pids[i], SIGTERM);
        }
    }
}

// Unified child process execution function
static int execute_child_process(const Command *cmd, size_t cmd_index,
                                 size_t total_commands, int (*pipes)[2]) {
    if (cmd == NULL || cmd->argv == NULL || cmd->argv[0] == NULL) {
        exit(EXIT_CODE_COMMAND_NOT_FOUND);
    }

    // Set up pipeline I/O first
    setup_pipeline_io(cmd_index, total_commands, pipes);

    // Handle file redirections (only for first/last commands)
    if (cmd_index == 0) {
        // First command - check for input redirection
        if (setup_input_redirection(&cmd->in) == -1) {
            exit(EXIT_CODE_COMMAND_NOT_FOUND);
        }
    }

    if (cmd_index == total_commands - 1) {
        // Last command - check for output redirection
        if (setup_output_redirection(&cmd->out) == -1) {
            exit(EXIT_CODE_COMMAND_NOT_FOUND);
        }
    }

    // Close all pipe file descriptors in child
    cleanup_pipes(pipes, total_commands - 1);

    // Execute the command
    if (execvp(cmd->argv[0], cmd->argv) == -1) {
        perror(cmd->argv[0]);
        exit(EXIT_CODE_COMMAND_NOT_FOUND);
    }

    return 0; // Never reached
}

// Simplified external command execution (non-pipeline)
static int exec_external(const Command *cmd) {
    if (cmd == NULL || cmd->argv == NULL || cmd->argv[0] == NULL) {
        return -1;
    }

    pid_t pid = fork();

    if (pid == -1) {
        perror("mumsh: fork");
        return -1;
    } else if (pid == 0) {
        // Child process
        if (setup_input_redirection(&cmd->in) == -1) {
            exit(EXIT_CODE_COMMAND_NOT_FOUND);
        }

        if (setup_output_redirection(&cmd->out) == -1) {
            exit(EXIT_CODE_COMMAND_NOT_FOUND);
        }

        if (execvp(cmd->argv[0], cmd->argv) == -1) {
            perror(cmd->argv[0]);
            exit(EXIT_CODE_COMMAND_NOT_FOUND);
        }

        exit(1); // Never reached
    } else {
        // Parent process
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

int exec_pipeline(const Pipeline *pipeline) {
    if (pipeline == NULL || pipeline->commands == NULL || pipeline->count == 0) {
        return -1;
    }

    if (pipeline->count == 1) {
        return exec_command(pipeline->commands[0]);
    }

    // Multi-command pipeline
    int(*pipes)[2] = (int(*)[2])malloc((pipeline->count - 1) * sizeof(int[2]));
    pid_t *pids = (pid_t *)malloc(pipeline->count * sizeof(pid_t));
    int exit_status = 0;

    if (pipes == NULL || pids == NULL) {
        free(pipes);
        free(pids);
        perror("mumsh: malloc");
        return -1;
    }

    // Create all pipes
    for (size_t i = 0; i < pipeline->count - 1; i++) {
        if (pipe(pipes[i]) == -1) {
            perror("mumsh: pipe");
            cleanup_pipes(pipes, i); // Clean up already created pipes
            free(pipes);
            free(pids);
            return -1;
        }
    }

    // Fork and execute each command
    for (size_t i = 0; i < pipeline->count; i++) {
        const Command *cmd = pipeline->commands[i];

        if (cmd == NULL || cmd->argv == NULL || cmd->argv[0] == NULL) {
            cleanup_pipes(pipes, pipeline->count - 1);
            cleanup_processes(pids, i);
            free(pipes);
            free(pids);
            return -1;
        }

        pids[i] = fork();

        if (pids[i] == -1) {
            perror("mumsh: fork");
            cleanup_pipes(pipes, pipeline->count - 1);
            cleanup_processes(pids, i);
            free(pipes);
            free(pids);
            return -1;

        } else if (pids[i] == 0) {
            // Child process - use unified execution function
            execute_child_process(cmd, i, pipeline->count, pipes);
            // Never returns
        }
    }

    // Parent process - close all pipes
    cleanup_pipes(pipes, pipeline->count - 1);

    // Wait for all children
    for (size_t i = 0; i < pipeline->count; i++) {
        int status = 0;
        if (waitpid(pids[i], &status, 0) == -1) {
            perror("mumsh: waitpid");
            continue;
        }

        // Use the exit status of the last command
        if (i == pipeline->count - 1) {
            if (WIFEXITED(status)) {
                exit_status = WEXITSTATUS(status);
            } else if (WIFSIGNALED(status)) {
                exit_status = EXIT_CODE_SIGNAL_BASE + WTERMSIG(status);
            }
        }
    }

    free(pipes);
    free(pids);
    return exit_status;
}
