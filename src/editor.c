#include "../include/editor.h"

#include <errno.h>
#include <stdio.h>
#include <string.h>
#include <termios.h>
#include <unistd.h>

#include "../include/mumsh.h"

static void refresh_input_line(const char *prompt, const char *buf,
                               size_t length, size_t cursor) {
    fputc('\r', stdout);
    fputs(prompt, stdout);
    fwrite(buf, sizeof(char), length, stdout);
    fputs("\033[K", stdout);

    if (length > cursor) {
        fprintf(stdout, "\033[%zuD", length - cursor);
    }
    fflush(stdout);
}

static void delete_character_at_cursor(char *buf, size_t *length, size_t cursor) {
    memmove(buf + cursor, buf + cursor + 1, *length - cursor - 1);
    (*length)--;
    buf[*length] = '\0';
}

static input_line_result_t read_interactive_line(char *buf, size_t buffer_size,
                                                  const char *prompt) {
    struct termios original_termios;
    if (tcgetattr(STDIN_FILENO, &original_termios) == -1) {
        perror("mumsh: tcgetattr");
        return INPUT_LINE_ERROR;
    }

    struct termios raw_termios = original_termios;
    raw_termios.c_lflag &= (tcflag_t) ~(ICANON | ECHO);
    raw_termios.c_cc[VMIN] = 1;
    raw_termios.c_cc[VTIME] = 0;

    if (tcsetattr(STDIN_FILENO, TCSANOW, &raw_termios) == -1) {
        perror("mumsh: tcsetattr");
        return INPUT_LINE_ERROR;
    }

    size_t length = 0;
    size_t cursor = 0;
    input_line_result_t result = INPUT_LINE_ERROR;
    buf[0] = '\0';

    while (true) {
        char c = '\0';
        ssize_t bytes_read = read(STDIN_FILENO, &c, sizeof(c));
        if (bytes_read == 0) {
            result = INPUT_LINE_EOF;
            break;
        }
        if (bytes_read == -1) {
            if (errno != EINTR) {
                perror("mumsh: read");
            }
            break;
        }

        if (c == '\n' || c == '\r') {
            fputc('\n', stdout);
            fflush(stdout);
            result = INPUT_LINE_READY;
            break;
        }

        if (c == '\004') {
            if (length == 0) {
                result = INPUT_LINE_EOF;
            } else {
                fputc('\n', stdout);
                fflush(stdout);
                result = INPUT_LINE_READY;
            }
            break;
        }

        if (c == '\b' || c == '\177') {
            if (cursor > 0) {
                cursor--;
                memmove(buf + cursor, buf + cursor + 1, length - cursor);
                length--;
                buf[length] = '\0';
                refresh_input_line(prompt, buf, length, cursor);
            }
            continue;
        }

        if (c == '\033') {
            char bracket = '\0';
            char sequence = '\0';
            if (read(STDIN_FILENO, &bracket, sizeof(bracket)) != 1 ||
                bracket != '[' ||
                read(STDIN_FILENO, &sequence, sizeof(sequence)) != 1) {
                continue;
            }

            if (sequence == 'D' && cursor > 0) {
                cursor--;
                refresh_input_line(prompt, buf, length, cursor);
            } else if (sequence == 'C' && cursor < length) {
                cursor++;
                refresh_input_line(prompt, buf, length, cursor);
            } else if (sequence == '3') {
                char terminator = '\0';
                if (read(STDIN_FILENO, &terminator, sizeof(terminator)) == 1 &&
                    terminator == '~' && cursor < length) {
                    delete_character_at_cursor(buf, &length, cursor);
                    refresh_input_line(prompt, buf, length, cursor);
                }
            }
            continue;
        }

        if (c >= ' ' && c <= '~') {
            if (length >= MUMSH_MAX_LINE || length + 1 >= buffer_size) {
                fputc('\a', stdout);
                fflush(stdout);
                continue;
            }

            memmove(buf + cursor + 1, buf + cursor, length - cursor);
            buf[cursor] = c;
            length++;
            cursor++;
            buf[length] = '\0';
            refresh_input_line(prompt, buf, length, cursor);
        }
    }

    if (tcsetattr(STDIN_FILENO, TCSANOW, &original_termios) == -1) {
        perror("mumsh: tcsetattr");
        return INPUT_LINE_ERROR;
    }

    return result;
}

input_line_result_t read_input_line(char *buf, size_t buffer_size, const char *prompt) {
    if (isatty(STDIN_FILENO) != 0) {
        return read_interactive_line(buf, buffer_size, prompt);
    }

    if (fgets(buf, (int)buffer_size, stdin) == NULL) {
        return feof(stdin) != 0 ? INPUT_LINE_EOF : INPUT_LINE_ERROR;
    }

    return INPUT_LINE_READY;
}
