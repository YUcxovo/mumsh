#include "../include/signalt.h"

#include <signal.h>
#include <stdio.h>

void handle_sigint(int sig) {
    (void)sig;
    printf("\n");
    fflush(stdout);
}

void init_sig(void) {
    struct sigaction sa;
    sa.sa_handler = handle_sigint;
    sigemptyset(&sa.sa_mask);
    sa.sa_flags = 0;
    sigaction(SIGINT, &sa, NULL);
}

void reset_sig(void) {
    struct sigaction sa;
    sa.sa_handler = SIG_DFL;
    sigemptyset(&sa.sa_mask);
    sa.sa_flags = 0;
    sigaction(SIGINT, &sa, NULL);
}
