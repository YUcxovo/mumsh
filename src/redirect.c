#include "../include/redirect.h"

#include <fcntl.h>
#include <stdio.h>
#include <unistd.h>

#include "../include/parser.h"

#define FILE_PERMISSIONS 0644

int setup_input_redirection(const Redirect *redirect) {
    if (redirect == NULL || redirect->type != RD_IN) {
        return 0;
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

int setup_output_redirection(const Redirect *redirect) {
    if (redirect == NULL || redirect->type == RD_NONE) {
        return 0;
    }

    int flags = O_WRONLY | O_CREAT;
    if (redirect->type == RD_OUT_TRUNC) {
        flags |= O_TRUNC;
    } else if (redirect->type == RD_OUT_APPEND) {
        flags |= O_APPEND;
    } else {
        return 0;
    }

    int out_fd = open(redirect->path, flags, FILE_PERMISSIONS);
    if (out_fd == -1) {
        fprintf(stderr, "%s: Permission denied\n", redirect->path);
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
