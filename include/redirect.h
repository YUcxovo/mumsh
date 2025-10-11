#ifndef INCLUDE_REDIRECT_H_
#define INCLUDE_REDIRECT_H_

#include "./parser.h"

// Set up input redirection for a command
int setup_input_redirection(const Redirect *redirect);

// Set up output redirection for a command
int setup_output_redirection(const Redirect *redirect);

#endif // INCLUDE_REDIRECT_H_