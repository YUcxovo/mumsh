# mumshell

![CI Status](https://img.shields.io/badge/CI-passing-brightgreen)
![Language](https://img.shields.io/badge/language-C-blue)
![License](https://img.shields.io/badge/license-Academic-yellow)

A simple shell implementation in C that supports essential shell features including command execution, I/O redirection, pipelines, and background jobs.

## Features

- **Command Execution**: Execute basic commands like `cat`, `echo`, `ls`
- **Built-in Commands**: Implement ul-in commands like `pwd`, `cd`, `exit`, `jobs`
- **I/O Redirection**: Support I/O redirection, including input `<`, output `>`, append `>>`
- **Pipelines**: Support chain commands with `|`, also support cascade pipes
- **Background Jobs**: Run commands in background with `&` and track with `jobs`
- **Quote Support**: Handle single and double quotes
- **Signal Handling**: Support proper CTRL-C and CTRL-D
- **Error Handling**: Show comprehensive error messages

## Build & Run

### Prerequisites
- A C17-compatible compiler such as `cc`, GCC, or Clang
- Clang for the sanitizer targets, especially MSan
- Python 3 for local tests
- Linux env

### Build
```bash
make                   # Build release version
make test              # Run local regression tests
make static            # Run static analysis
make lint              # Run code linting
make tidy              # Run clang-tidy checks
```

The default build uses `CC` (default: `cc`). Sanitizer targets use `CLANG` (default: `clang`), which can be overridden when a specific version is needed.

```bash
make CC=gcc
make msan CLANG=clang-18
```

### Run
```bash
./mumsh
```

## Project Structure
```
+-- src/
|   +-- main.c             # Main entry point and REPL loop
|   +-- lexer.c            # Tokenization and quote handling
|   +-- parser.c           # Command parsing and syntax validation
|   +-- exec.c             # Process execution and pipeline management
|   +-- builtin.c          # Built-in commands
|   +-- jobs.c             # Background job tracking and management
|   +-- redirect.c         # I/O redirection handling
|   +-- signalt.c          # Signal handling
|   +-- cleanup.c          # Memory management and cleanup
|   +-- syntax.c           # Syntax validation utilities
|   +-- arrays.c           # Dynamic array management
+-- include/
|   +-- mumsh.h            # Main shell constants and definitions
|   +-- lexer.h            # Lexer interface and token definitions
|   +-- parser.h           # Parser interface and data structures
|   +-- exec.h             # Execution engine interface
|   +-- builtin.h          # Built-in command declarations
|   +-- jobs.h             # Job management interface
|   +-- redirect.h         # I/O redirection interface
|   +-- signalt.h          # Signal handling interface
|   +-- cleanup.h          # Memory cleanup interface
|   +-- syntax.h           # Syntax validation interface
|   +-- arrays.h           # Array utility interface
|   +-- util.h             # Common utilities and helpers
+-- Makefile
+-- CHANGELOG.md
+-- README.md
```
