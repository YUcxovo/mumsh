#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "../include/cleanup.h"
#include "../include/exec.h"
#include "../include/jobs.h"
#include "../include/editor.h"
#include "../include/mumsh.h"
#include "../include/parser.h"
#include "../include/signalt.h"

#define MAX_ACCUMULATED_LINE 4096

static void discard_remaining_line(void) {
    int c = 0;
    while ((c = getchar()) != '\n' && c != EOF) {
    }
}

int main(void) {
    char buf[MUMSH_MAX_LINE + 2];
    char accumulated_line[MAX_ACCUMULATED_LINE];
    bool in_continuation = false;

    init_sig();
    jobs_init();

    while (true) {
        jobs_update_status();
        jobs_cleanup_done();

        const char *prompt = in_continuation ? MUMSH_CONT_PROMPT : MUMSH_PROMPT;
        fputs(prompt, stdout);
        fflush(stdout);

        input_line_result_t input_result = read_input_line(buf, sizeof(buf), prompt);

        if (input_result != INPUT_LINE_READY) {
            if (input_result == INPUT_LINE_EOF) {
                if (!in_continuation) {
                    puts("exit");
                    fflush(stdout);
                    break;
                } else {
                    in_continuation = false;
                    accumulated_line[0] = '\0';
                    continue;
                }
            }
            continue;
        }

        size_t len = strlen(buf);
        if (len > 0 && buf[len - 1] == '\n') {
            buf[len - 1] = '\0';
        } else if (len > MUMSH_MAX_LINE) {
            discard_remaining_line();
            fprintf(stderr, "mumsh: command line too long\n");
            in_continuation = false;
            accumulated_line[0] = '\0';
            continue;
        }

        if (strlen(buf) == 0) {
            continue;
        }

        if (in_continuation) {
            size_t acc_len = strlen(accumulated_line);
            if (acc_len + strlen(buf) + 2 < MAX_ACCUMULATED_LINE) {
                accumulated_line[acc_len] = ' ';
                accumulated_line[acc_len + 1] = '\0';
                strncat(accumulated_line, buf, MAX_ACCUMULATED_LINE - acc_len - 2);
            } else {
                fprintf(stderr, "mumsh: command line too long\n");
                in_continuation = false;
                accumulated_line[0] = '\0';
                continue;
            }
        } else {
            strncpy(accumulated_line, buf, MAX_ACCUMULATED_LINE - 1);
            accumulated_line[MAX_ACCUMULATED_LINE - 1] = '\0';
        }

        parser_result_t *result = parse_pipeline(accumulated_line);
        if (result == NULL) {
            in_continuation = false;
            accumulated_line[0] = '\0';
            continue;
        }

        if (result->incomplete_quote || result->needs_continuation) {
            in_continuation = true;
            free_parser_result(result);
            continue;
        }

        in_continuation = false;
        accumulated_line[0] = '\0';

        if (result->pipeline == NULL) {
            free_parser_result(result);
            continue;
        }

        int exit_code = exec_pipeline(result->pipeline);
        free_parser_result(result);

        (void)exit_code;
    }

    jobs_cleanup_all();
    return 0;
}
