#include "../include/arrays.h"

#include <stdlib.h>

#include "../include/parser.h"

char **expand_argv_array(char **argv, size_t *capacity) {
    size_t old_capacity = *capacity;
    size_t new_capacity = old_capacity * 2;

    if (new_capacity < old_capacity) {
        return NULL;
    }
    char **new_argv = (char **)realloc(argv, new_capacity * sizeof(char *));
    if (new_argv == NULL) {
        return NULL;
    }
    for (size_t i = old_capacity; i < new_capacity; i++) {
        new_argv[i] = NULL;
    }

    *capacity = new_capacity;
    return new_argv;
}

Command **expand_pipeline_array(Command **commands, size_t *capacity) {
    size_t old_capacity = *capacity;
    size_t new_capacity = old_capacity * 2;

    if (new_capacity < old_capacity) {
        return NULL;
    }

    Command **new_commands = (Command **)realloc(commands, new_capacity * sizeof(Command *));
    if (new_commands == NULL) {
        return NULL;
    }
    for (size_t i = old_capacity; i < new_capacity; i++) {
        new_commands[i] = NULL;
    }
    *capacity = new_capacity;
    return new_commands;
}
