#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "mumsh.h"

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

        // Exit
        if (strcmp(buf, "exit") == 0) {
            puts("exit");
            break;
        }
    }

    return 0;
}
