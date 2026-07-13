#include "../include/exec.h"

#include <errno.h>
#include <signal.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/wait.h>
#include <unistd.h>

#include "../include/builtin.h"
#include "../include/jobs.h"
#include "../include/parser.h"
#include "../include/redirect.h"
#include "../include/signalt.h"

#define EXIT_CODE_COMMAND_NOT_FOUND 127
#define EXIT_CODE_SIGNAL_BASE 128

typedef void (*child_exec_fn_t)(const Command *cmd);

static void setup_pipeline_io(size_t cmd_index, size_t total_commands, int (*pipes)[2]);
static void cleanup_pipes(int (*pipes)[2], size_t pipe_count);
static void terminate_and_reap_children(const pid_t *pids, size_t count);
static int execute_child_process(const Command *cmd, size_t cmd_index,
                                 size_t total_commands, int (*pipes)[2]);
static int exec_with_fork(const Command *cmd, child_exec_fn_t child_exec_fn);
static int exec_builtin_with_redirection(const Command *cmd);
static void exec_builtin_child(const Command *cmd);
static void exec_external_child(const Command *cmd);
static int restore_standard_stream(int saved_fd, int standard_fd, const char *name);

static void setup_pipeline_io(size_t cmd_index, size_t total_commands, int (*pipes)[2]) {
    if (cmd_index > 0) {
        if (dup2(pipes[cmd_index - 1][0], STDIN_FILENO) == -1) {
            perror("mumsh: dup2 stdin");
            exit(EXIT_CODE_COMMAND_NOT_FOUND);
        }
    }

    if (cmd_index < total_commands - 1) {
        if (dup2(pipes[cmd_index][1], STDOUT_FILENO) == -1) {
            perror("mumsh: dup2 stdout");
            exit(EXIT_CODE_COMMAND_NOT_FOUND);
        }
    }
}

static void cleanup_pipes(int (*pipes)[2], size_t pipe_count) {
    if (pipes == NULL) {
        return;
    }

    for (size_t i = 0; i < pipe_count; i++) {
        close(pipes[i][0]);
        close(pipes[i][1]);
    }
}

static void terminate_and_reap_children(const pid_t *pids, size_t count) {
    for (size_t i = 0; i < count; i++) {
        if (pids[i] > 0) {
            (void)kill(pids[i], SIGTERM);
        }
    }

    for (size_t i = 0; i < count; i++) {
        if (pids[i] <= 0) {
            continue;
        }

        int status = 0;
        while (waitpid(pids[i], &status, 0) == -1 && errno == EINTR) {
        }
    }
}

static int execute_child_process(const Command *cmd, size_t cmd_index,
                                 size_t total_commands, int (*pipes)[2]) {
    if (cmd == NULL || cmd->argv == NULL || cmd->argv[0] == NULL) {
        exit(EXIT_CODE_COMMAND_NOT_FOUND);
    }

    reset_sig();

    setup_pipeline_io(cmd_index, total_commands, pipes);

    cleanup_pipes(pipes, total_commands - 1);

    if (cmd_index == 0) {
        if (setup_input_redirection(&cmd->in) == -1) {
            exit(EXIT_CODE_COMMAND_NOT_FOUND);
        }
    }

    if (cmd_index == total_commands - 1) {
        if (setup_output_redirection(&cmd->out) == -1) {
            exit(EXIT_CODE_COMMAND_NOT_FOUND);
        }
    }

    if (is_builtin_command(cmd->argv[0])) {
        exec_builtin_child(cmd);
    } else {
        exec_external_child(cmd);
    }

    return 0;
}

static int exec_with_fork(const Command *cmd, child_exec_fn_t child_exec_fn) {
    if (cmd == NULL || cmd->argv == NULL || cmd->argv[0] == NULL) {
        return -1;
    }

    pid_t pid = fork();

    if (pid == -1) {
        perror("mumsh: fork");
        return -1;
    } else if (pid == 0) {
        reset_sig();

        if (setup_input_redirection(&cmd->in) == -1) {
            exit(EXIT_CODE_COMMAND_NOT_FOUND);
        }

        if (setup_output_redirection(&cmd->out) == -1) {
            exit(EXIT_CODE_COMMAND_NOT_FOUND);
        }

        child_exec_fn(cmd);

        exit(EXIT_CODE_COMMAND_NOT_FOUND);
    } else {
        int status = 0;

        if (!cmd->background) {
            if (waitpid(pid, &status, 0) == -1) {
                // perror("mumsh: waitpid");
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

static void exec_builtin_child(const Command *cmd) {
    int result = exec_builtin(cmd);
    exit(result);
}

static void exec_external_child(const Command *cmd) {
    if (execvp(cmd->argv[0], cmd->argv) == -1) {
        if (errno == ENOENT) {
            fprintf(stderr, "%s: command not found\n", cmd->argv[0]);
        } else {
            perror(cmd->argv[0]);
        }
        exit(EXIT_CODE_COMMAND_NOT_FOUND);
    }
}

static int restore_standard_stream(int saved_fd, int standard_fd, const char *name) {
    if (saved_fd == -1) {
        return 0;
    }

    int result = 0;
    if (dup2(saved_fd, standard_fd) == -1) {
        perror(name);
        result = -1;
    }
    close(saved_fd);
    return result;
}

static int exec_builtin_with_redirection(const Command *cmd) {
    int saved_stdin = -1;
    int saved_stdout = -1;

    if (cmd->in.type != RD_NONE) {
        saved_stdin = dup(STDIN_FILENO);
        if (saved_stdin == -1) {
            perror("mumsh: dup stdin");
            return 1;
        }

        if (setup_input_redirection(&cmd->in) == -1) {
            close(saved_stdin);
            return 1;
        }
    }

    if (cmd->out.type != RD_NONE) {
        saved_stdout = dup(STDOUT_FILENO);
        if (saved_stdout == -1) {
            perror("mumsh: dup stdout");
            (void)restore_standard_stream(saved_stdin, STDIN_FILENO, "mumsh: dup2 stdin");
            return 1;
        }

        if (setup_output_redirection(&cmd->out) == -1) {
            close(saved_stdout);
            (void)restore_standard_stream(saved_stdin, STDIN_FILENO, "mumsh: dup2 stdin");
            return 1;
        }
    }

    int result = exec_builtin(cmd);

    if (cmd->out.type != RD_NONE && fflush(stdout) == EOF) {
        perror("mumsh: fflush stdout");
        result = 1;
    }

    if (restore_standard_stream(saved_stdin, STDIN_FILENO, "mumsh: dup2 stdin") == -1) {
        result = 1;
    }
    if (restore_standard_stream(saved_stdout, STDOUT_FILENO, "mumsh: dup2 stdout") == -1) {
        result = 1;
    }

    return result;
}

static int exec_external(const Command *cmd) {
    return exec_with_fork(cmd, exec_external_child);
}

int exec_command(const Command *cmd) {
    if (cmd == NULL || cmd->argv == NULL || cmd->argv[0] == NULL) {
        return -1;
    }

    if (is_builtin_command(cmd->argv[0])) {
        if (cmd->in.type != RD_NONE || cmd->out.type != RD_NONE) {
            return exec_builtin_with_redirection(cmd);
        }
        return exec_builtin(cmd);
    }

    return exec_external(cmd);
}

int exec_pipeline(const Pipeline *pipeline) {
    if (pipeline == NULL || pipeline->commands == NULL || pipeline->count == 0) {
        return -1;
    }

    if (pipeline->count == 1 && !pipeline->background) {
        return exec_command(pipeline->commands[0]);
    }

    int(*pipes)[2] = NULL;
    if (pipeline->count > 1) {
        pipes = (int(*)[2])calloc(pipeline->count - 1, sizeof(int[2]));
        if (pipes == NULL) {
            perror("mumsh: calloc");
            return -1;
        }
    }

    pid_t *pids = (pid_t *)calloc(pipeline->count, sizeof(pid_t));
    if (pids == NULL) {
        free(pipes);
        perror("mumsh: calloc");
        return -1;
    }

    if (pipeline->count > 1) {
        for (size_t i = 0; i < pipeline->count - 1; i++) {
            if (pipe(pipes[i]) == -1) {
                perror("mumsh: pipe");
                cleanup_pipes(pipes, i);
                free(pipes);
                free(pids);
                return -1;
            }
        }
    }

    int prev_read_fd = -1;

    for (size_t i = 0; i < pipeline->count; i++) {
        const Command *cmd = pipeline->commands[i];

        if (cmd == NULL || cmd->argv == NULL || cmd->argv[0] == NULL) {
            if (pipes != NULL) {
                cleanup_pipes(pipes, pipeline->count - 1);
            }
            terminate_and_reap_children(pids, i);
            free(pipes);
            free(pids);
            return -1;
        }

        pids[i] = fork();

        if (pids[i] == -1) {
            perror("mumsh: fork");
            if (pipes != NULL) {
                cleanup_pipes(pipes, pipeline->count - 1);
            }
            terminate_and_reap_children(pids, i);
            free(pipes);
            free(pids);
            return -1;

        } else if (pids[i] == 0) {
            execute_child_process(cmd, i, pipeline->count, pipes);
        } else {
            if (prev_read_fd != -1) {
                close(prev_read_fd);
            }

            if (i < pipeline->count - 1) {
                prev_read_fd = pipes[i][0];
                close(pipes[i][1]);
            }
        }
    }

    if (prev_read_fd != -1) {
        close(prev_read_fd);
    }

    if (pipeline->background) {
        const char *cmdline = (pipeline->original_cmdline != NULL) ? pipeline->original_cmdline : "";
        int job_id = jobs_add(pids, pipeline->count, cmdline);
        if (job_id > 0) {
            printf("[%d] %s\n", job_id, cmdline);
            fflush(stdout);
        }
        free(pipes);
        free(pids);
        return 0;
    } else {
        int exit_status = 0;
        for (size_t i = 0; i < pipeline->count; i++) {
            int status = 0;
            if (waitpid(pids[i], &status, 0) == -1) {
                // perror("mumsh: waitpid");
                continue;
            }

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
}
