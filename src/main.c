#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "../include/exec.h"
#include "../include/mumsh.h"
#include "../include/parser.h"

int main(void) {
    char buf[MUMSH_MAX_LINE + 2];

    while (true) {
        fputs(MUMSH_PROMPT, stdout);
        fflush(stdout);

        if (fgets(buf, sizeof buf, stdin) == NULL) {
            puts("exit");
            fflush(stdout);
            break;
        }

        // Handle input
        size_t n = strlen(buf);
        if (n > 0 && buf[n - 1] == '\n') {
            buf[n - 1] = '\0';
        } else {
            int ch = 0;
            do {
                ch = getchar();
            } while (ch != '\n' && ch != EOF);
        }

        if (strlen(buf) == 0) {
            continue;
        }

        // Parse all input as pipeline (single command = pipeline with count=1)
        Pipeline *pipeline = parse_pipeline(buf);
        if (pipeline == NULL) {
            fprintf(stderr, "mumsh: command line parsing error\n");
            continue;
        }

        int exit_code = exec_pipeline(pipeline);
        free_pipeline(pipeline);

        (void)exit_code;
    }

    return 0;
}
