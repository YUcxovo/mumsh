#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "../include/exec.h"
#include "../include/mumsh.h"
#include "../include/parser.h"
#include "../include/signalt.h"

int main(void) {
    char buf[MUMSH_MAX_LINE + 2];

    init_sig();

    while (true) {
        fputs(MUMSH_PROMPT, stdout);
        fflush(stdout);

        if (fgets(buf, sizeof(buf), stdin) == NULL) {
            if (feof(stdin) != 0) {
                puts("exit");
                fflush(stdout);
                break;
            }
            continue;
        }

        size_t len = strlen(buf);
        if (len > 0 && buf[len - 1] == '\n') {
            buf[len - 1] = '\0';
        }

        if (strlen(buf) == 0) {
            continue;
        }

        Pipeline *pipeline = parse_pipeline(buf);
        if (pipeline == NULL) {
            // fprintf(stderr, "mumsh: command line parsing error\n");
            continue;
        }

        int exit_code = exec_pipeline(pipeline);
        free_pipeline(pipeline);

        (void)exit_code;
    }

    return 0;
}
