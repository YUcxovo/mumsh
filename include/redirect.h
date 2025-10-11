#ifndef INCLUDE_REDIRECT_H_
#define INCLUDE_REDIRECT_H_

#include "./parser.h"

int setup_input_redirection(const Redirect *redirect);

int setup_output_redirection(const Redirect *redirect);

#endif // INCLUDE_REDIRECT_H_
